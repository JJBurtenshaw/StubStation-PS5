// SystemStation - a GSDevice with no GPU behind it, for PCSX2X6's software renderer (tools/build-pcsx2x6.sh).
//
// PCSX2's software renderer draws on the CPU but hands each output circuit to a GSDevice, whose shaders merge the two
// circuits, deinterlace and present. This one keeps textures in memory and does those steps on the CPU, so that the
// first boots depend on no Vulkan. It is not a renderer: the hardware renderer's calls are refused.
// The steps follow bin/resources/shaders/vulkan/merge.glsl and interlace.glsl at the PS2's own resolution, with the
// nearest pixel where they filter. Not done: the EXTWRITE feedback write (its result is left unwritten), FXAA,
// shade boost, CAS and the OSD.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "GSDeviceMemory.h"

#include "GS/GS.h"
#include "GS/Renderers/Common/GSDevice.h"
#include "ImGui/ImGuiManager.h"
#include "common/Assertions.h"
#include "imgui.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace
{
	class TextureMemory final : public GSTexture
	{
	public:
		TextureMemory(Type type, int width, int height, int levels, Format format)
		{
			m_type = type;
			m_format = format;
			m_size = GSVector2i(width, height);
			m_mipmap_levels = levels;
			m_bpp = (format == Format::UNorm8) ? 1 : (format == Format::UInt16) ? 2 : (format == Format::ColorHDR || format == Format::ColorClip) ? 8 : 4;
			m_pixels.resize(static_cast<size_t>(width) * height * m_bpp);
		}

		void* GetNativeHandle() const override { return const_cast<TextureMemory*>(this); }

		bool Update(const GSVector4i& r, const void* data, int pitch, int layer) override
		{
			if (layer != 0)
				return true;
			CommitClear();
			const GSVector4i rc = r.rintersect(GetRect());
			if (rc.rempty())
				return true;
			const u8* src = static_cast<const u8*>(data);
			for (int y = rc.y; y < rc.w; y++)
				std::memcpy(At(rc.x, y), src + static_cast<size_t>(y - r.y) * pitch + static_cast<size_t>(rc.x - r.x) * m_bpp, static_cast<size_t>(rc.z - rc.x) * m_bpp);
			m_state = State::Dirty;
			return true;
		}

		bool Map(GSMap& m, const GSVector4i* r, int layer) override
		{
			if (layer != 0)
				return false;
			CommitClear();
			m.pitch = m_size.x * m_bpp;
			m.bits = r ? At(r->x, r->y) : At(0, 0);
			m_state = State::Dirty;
			return true;
		}

		void Unmap() override {}
		void GenerateMipmap() override {}
#ifdef PCSX2_DEVBUILD
		void SetDebugName(std::string_view name) override {}
#endif

		// Clears are deferred, as in the other devices: they are written when the texture is next used.
		void CommitClear()
		{
			if (m_state == State::Dirty)
				return;
			if (m_bpp == 4 && !IsDepthLike())
				std::fill_n(reinterpret_cast<u32*>(m_pixels.data()), m_pixels.size() / 4, m_state == State::Cleared ? m_clear_value.color : 0u);
			else
				std::memset(m_pixels.data(), 0, m_pixels.size());
			m_state = State::Dirty;
		}

		u8* At(int x, int y) { return m_pixels.data() + (static_cast<size_t>(y) * m_size.x + x) * m_bpp; }
		u32* Row(int y) { return reinterpret_cast<u32*>(At(0, y)); }
		int GetBytesPerPixel() const { return m_bpp; }

	private:
		int m_bpp;
		std::vector<u8> m_pixels;
	};

	class DownloadTextureMemory final : public GSDownloadTexture
	{
	public:
		DownloadTextureMemory(u32 width, u32 height, GSTexture::Format format)
			: GSDownloadTexture(width, height, format)
			, m_data(static_cast<size_t>(width) * height * 8)
		{
			m_map_pointer = m_data.data();
		}

		void CopyFromTexture(const GSVector4i& drc, GSTexture* stex, const GSVector4i& src, u32 src_level, bool) override
		{
			TextureMemory* tex = static_cast<TextureMemory*>(stex);
			tex->CommitClear();
			const int bpp = tex->GetBytesPerPixel();
			m_current_pitch = m_width * bpp;
			for (int y = 0; y < drc.height(); y++)
				std::memcpy(&m_data[static_cast<size_t>(drc.y + y) * m_current_pitch + drc.x * bpp], tex->At(src.x, src.y + y), static_cast<size_t>(drc.width()) * bpp);
		}

		bool Map(const GSVector4i&) override { return true; }
		void Unmap() override {}
		void Flush() override {}
#ifdef PCSX2_DEVBUILD
		void SetDebugName(std::string_view name) override {}
#endif

	private:
		std::vector<u8> m_data;
	};

	// Where each pixel of [first, last) along one axis comes from: the drawn span is d0..d1, the texture span s0..s1
	struct Span
	{
		int first = 0;
		int last = 0;
		std::vector<int> from;

		Span(float d0, float d1, float s0, float s1, int dest_size, int source_size)
		{
			if (!(d1 > d0) || source_size <= 0)
				return;
			first = std::clamp(static_cast<int>(std::ceil(d0 - 0.5f)), 0, dest_size);
			last = std::clamp(static_cast<int>(std::ceil(d1 - 0.5f)), first, dest_size);
			from.resize(last - first);
			for (int i = first; i < last; i++)
			{
				const float t = (static_cast<float>(i) + 0.5f - d0) / (d1 - d0);
				from[i - first] = std::clamp(static_cast<int>(std::floor((s0 + (s1 - s0) * t) * static_cast<float>(source_size))), 0, source_size - 1);
			}
		}
	};

	__fi u32 Blend(u32 src, u32 dst, u32 alpha) // alpha 0..255
	{
		const u32 inv = 255 - alpha;
		u32 out = 0;
		for (int shift = 0; shift < 32; shift += 8)
			out |= ((((src >> shift) & 0xff) * alpha + ((dst >> shift) & 0xff) * inv + 127) / 255) << shift;
		return out;
	}

	__fi u32 Average(u32 a, u32 b) { return (a & b) + (((a ^ b) & 0xfefefefeu) >> 1); }

	__fi int MaxDifference(u32 a, u32 b) // of red, green and blue
	{
		int m = 0;
		for (int shift = 0; shift < 24; shift += 8)
			m = std::max(m, std::abs(static_cast<int>((a >> shift) & 0xff) - static_cast<int>((b >> shift) & 0xff)));
		return m;
	}

	template <typename F>
	void ForEachPixel(TextureMemory* src, const GSVector4& sRect, TextureMemory* dst, const GSVector4& dRect, F&& f)
	{
		const Span xs(dRect.x, dRect.z, sRect.x, sRect.z, dst->GetWidth(), src->GetWidth());
		const Span ys(dRect.y, dRect.w, sRect.y, sRect.w, dst->GetHeight(), src->GetHeight());
		for (int y = ys.first; y < ys.last; y++)
		{
			const u32* s = src->Row(ys.from[y - ys.first]);
			u32* d = dst->Row(y);
			for (int x = xs.first; x < xs.last; x++)
				d[x] = f(s[xs.from[x - xs.first]], d[x]);
		}
	}

	class DeviceMemory final : public GSDevice
	{
	public:
		DeviceMemory()
		{
			m_name = "Memory (software renderer)";
			m_max_texture_size = 8192;
		}

		bool Create(GSVSyncMode vsync_mode, bool allow_present_throttle) override
		{
			// the libretro core paces the emulator, so no frame is ever skipped here
			return GSDevice::Create(vsync_mode, false) && AcquireWindow(true);
		}

		RenderAPI GetRenderAPI() const override { return RenderAPI::None; }
		bool HasSurface() const override { return true; }
		void DestroySurface() override {}
		bool UpdateWindow() override { return true; }
		void ResizeWindow(u32, u32, float) override {}
		bool SupportsExclusiveFullscreen() const override { return false; }
		void SetVSyncMode(GSVSyncMode mode, bool) override { m_vsync_mode = mode; }
		std::string GetDriverInfo() const override { return m_name; }
		bool SetGPUTimingEnabled(bool) override { return false; }
		float GetAndResetAccumulatedGPUTime() override { return 0.0f; }
		void PushDebugGroup(const char*, ...) override {}
		void PopDebugGroup() override {}
		void InsertDebugMessage(DebugMessageCategory, const char*, ...) override {}
		void ClearSamplerCache() override {}

		PresentResult BeginPresent(bool frame_skip) override
		{
			m_presented = false;
			return frame_skip ? PresentResult::FrameSkipped : PresentResult::OK;
		}

		void EndPresent() override
		{
			ImGui::Render(); // ends its frame; the host app draws its own overlays
			if (!m_presented)
				GSDeviceMemoryPresent(nullptr, 0, 0, 0);
		}

		void PresentRect(GSTexture* sTex, const GSVector4& sRect, GSTexture* dTex, const GSVector4&, PresentShader, float, Filter) override
		{
			if (dTex)
				return;
			TextureMemory* src = static_cast<TextureMemory*>(sTex);
			src->CommitClear();
			const int w = src->GetWidth(), h = src->GetHeight();
			const int x0 = std::clamp(static_cast<int>(std::lround(sRect.x * w)), 0, w), x1 = std::clamp(static_cast<int>(std::lround(sRect.z * w)), x0, w);
			const int y0 = std::clamp(static_cast<int>(std::lround(sRect.y * h)), 0, h), y1 = std::clamp(static_cast<int>(std::lround(sRect.w * h)), y0, h);
			if (x1 > x0 && y1 > y0)
			{
				GSDeviceMemoryPresent(src->Row(y0) + x0, x1 - x0, y1 - y0, w);
				m_presented = true;
			}
		}

		std::unique_ptr<GSDownloadTexture> CreateDownloadTexture(u32 width, u32 height, GSTexture::Format format) override
		{
			return std::make_unique<DownloadTextureMemory>(width, height, format);
		}

		void CopyRect(GSTexture* sTex, GSTexture* dTex, const GSVector4i& r, u32 destX, u32 destY) override
		{
			TextureMemory* src = static_cast<TextureMemory*>(sTex);
			TextureMemory* dst = static_cast<TextureMemory*>(dTex);
			src->CommitClear();
			dst->CommitClear();
			const int w = std::min(r.width(), dst->GetWidth() - static_cast<int>(destX));
			const int h = std::min(r.height(), dst->GetHeight() - static_cast<int>(destY));
			if (w <= 0 || src->GetBytesPerPixel() != dst->GetBytesPerPixel())
				return;
			for (int y = 0; y < h; y++)
				std::memcpy(dst->At(destX, destY + y), src->At(r.x, r.y + y), static_cast<size_t>(w) * src->GetBytesPerPixel());
		}

		// The hardware renderer's: never called with the software renderer
		void UpdateCLUTTexture(GSTexture*, float, u32, u32, GSTexture*, u32, u32) override { Unsupported(); }
		void ConvertToIndexedTexture(GSTexture*, float, u32, u32, u32, u32, GSTexture*, u32, u32) override { Unsupported(); }
		void FilteredDownsampleTexture(GSTexture*, GSTexture*, u32, const GSVector2i&, const GSVector4&) override { Unsupported(); }
		void RenderHW(GSHWDrawConfig&) override { Unsupported(); }

	protected:
		GSTexture* CreateSurface(GSTexture::Type type, int width, int height, int levels, GSTexture::Format format) override
		{
			return new TextureMemory(type, width, height, levels, format);
		}

		void DoStretchRect(GSTexture* sTex, const GSVector4& sRect, GSTexture* dTex, const GSVector4& dRect, ShaderConvertSelector, Filter) override
		{
			TextureMemory* src = static_cast<TextureMemory*>(sTex);
			TextureMemory* dst = static_cast<TextureMemory*>(dTex);
			if (src->GetBytesPerPixel() != 4 || dst->GetBytesPerPixel() != 4)
				return;
			src->CommitClear();
			dst->CommitClear();
			ForEachPixel(src, sRect, dst, dRect, [](u32 s, u32) { return s; });
		}

		void DoMerge(GSTexture* sTex[3], GSVector4* sRect, GSTexture* dTex, GSVector4* dRect, const GSRegPMODE& PMODE, const GSRegEXTBUF&, u32 c, const Filter) override
		{
			TextureMemory* dst = static_cast<TextureMemory*>(dTex);
			dst->SetClearColor(c); // the background, outside both circuits' rectangles
			dst->CommitClear();
			if (sTex[1] && PMODE.SLBG == 0)
			{
				TextureMemory* src = static_cast<TextureMemory*>(sTex[1]);
				src->CommitClear();
				ForEachPixel(src, sRect[1], dst, dRect[1], [](u32 s, u32) { return s; });
			}
			if (sTex[0])
			{
				TextureMemory* src = static_cast<TextureMemory*>(sTex[0]);
				src->CommitClear();
				if (PMODE.MMOD)
				{
					const u32 alpha = PMODE.ALP;
					ForEachPixel(src, sRect[0], dst, dRect[0], [alpha](u32 s, u32 d) { return Blend(s, d, alpha); });
				}
				else
				{
					// the PS2's alpha: 0x80 is opaque
					ForEachPixel(src, sRect[0], dst, dRect[0], [](u32 s, u32 d) { return Blend(s, d, std::min((s >> 24) * 2u, 255u)); });
				}
			}
		}

		void DoInterlace(GSTexture* sTex, const GSVector4&, GSTexture* dTex, const GSVector4& dRect, ShaderInterlace shader, Filter, const InterlaceConstantBuffer& cb) override
		{
			TextureMemory* src = static_cast<TextureMemory*>(sTex);
			TextureMemory* dst = static_cast<TextureMemory*>(dTex);
			src->CommitClear();
			dst->CommitClear();
			const int width = std::min(src->GetWidth(), dst->GetWidth());
			const size_t row_size = static_cast<size_t>(width) * 4;
			const int src_h = src->GetHeight(), dst_h = dst->GetHeight();
			const int index = static_cast<int>(cb.ZrH.x), field = index & 1, bank = index >> 1;
			const int top = static_cast<int>(std::lround(dRect.y));

			switch (shader)
			{
				case ShaderInterlace::WEAVE:
				case ShaderInterlace::BOB:
				case ShaderInterlace::MAD_BUFFER:
				{
					// lines of the frame are copied where they are: those of one field, or all of them (bob)
					const int lines = dst_h / 2;
					const int line_offset = (shader == ShaderInterlace::MAD_BUFFER) ? ((((lines + 1) >> 1) << 1) - lines) & bank : 0;
					for (int y = 0; y < src_h; y++)
					{
						const int to = top + y;
						if (to < 0 || to >= dst_h)
							continue;
						if (shader == ShaderInterlace::BOB || ((to + line_offset) & 1) == field)
							std::memcpy(dst->Row(to), src->Row(y), row_size);
					}
					break;
				}

				case ShaderInterlace::BLEND:
					for (int y = 0; y < std::min(src_h, dst_h); y++)
					{
						const u32* above = src->Row(std::max(y - 1, 0));
						const u32* line = src->Row(y);
						const u32* below = src->Row(std::min(y + 1, src_h - 1));
						u32* out = dst->Row(y);
						for (int x = 0; x < width; x++)
							out[x] = Average(Average(above[x], below[x]), line[x]);
					}
					break;

				case ShaderInterlace::MAD_RECONSTRUCT:
				{
					// the banks holding this frame's field and those of one, two and three frames back, by index
					static constexpr u8 banks[4][4] = {{0, 1, 1, 0}, {0, 0, 1, 1}, {1, 0, 0, 1}, {1, 1, 0, 0}};
					const u8* from = banks[index & 3];
					const auto line = [&](int age, int y) { return src->Row(std::clamp(y + from[age] * dst_h, 0, src_h - 1)); };
					constexpr int threshold = static_cast<int>(MAD_SENSITIVITY * 255.0f); // differences above it are motion
					for (int y = 0; y < dst_h; y++)
					{
						u32* out = dst->Row(y);
						if ((y & 1) == field)
						{
							std::memcpy(out, line(0, y), row_size);
							continue;
						}
						const u32* cn = line(1, y);
						if (y == 0 || y == dst_h - 1)
						{
							std::memcpy(out, cn, row_size);
							continue;
						}
						const u32 *hn = line(0, y - 1), *ln = line(0, y + 1);
						const u32 *ho = line(2, y - 1), *lo = line(2, y + 1), *co = line(3, y);
						for (int x = 0; x < width; x++)
						{
							const int motion = std::max({MaxDifference(hn[x], ho[x]), MaxDifference(cn[x], co[x]), MaxDifference(ln[x], lo[x])});
							bool interpolate = motion > threshold;
							if (!interpolate && motion != 0)
							{
								const float around = MaxDifference(hn[x], ln[x]) / 255.0f - MAD_SENSITIVITY;
								const float centre = MaxDifference(hn[x], cn[x]) / 255.0f - MAD_SENSITIVITY;
								interpolate = around < 0.0f && centre >= around * 0.90f;
							}
							out[x] = interpolate ? Average(hn[x], ln[x]) : cn[x];
						}
					}
					break;
				}

				default:
					break;
			}
			dst->SetState(GSTexture::State::Dirty);
		}

		void DoFXAA(GSTexture* sTex, GSTexture* dTex) override { CopyRect(sTex, dTex, sTex->GetRect(), 0, 0); }
		void DoShadeBoost(GSTexture* sTex, GSTexture* dTex, const float[4]) override { CopyRect(sTex, dTex, sTex->GetRect(), 0, 0); }
		bool DoCAS(GSTexture*, GSTexture*, bool, const std::array<u32, NUM_CAS_CONSTANTS>&) override { return false; }

	private:
		static void Unsupported() { pxFailRel("The memory device has no hardware renderer"); }
		bool m_presented = false;
	};
} // namespace

std::unique_ptr<GSDevice> MakeGSDeviceMemory()
{
	return std::make_unique<DeviceMemory>();
}
