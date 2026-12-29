// SPDX-FileCopyrightText: 2002-2026 PCSX2 Dev Team, SystemStation
// SPDX-License-Identifier: GPL-3.0+
//
// PCSX2X6 on the PS5: memory, page faults and the clock, in place of common/Linux/LnxHostSys.cpp and LnxMisc.cpp.
//
// The emulator's memory is one reserved range, as it is on Linux: the machine's RAM and tables, then the recompilers'
// code, so that generated code reaches both with 32-bit displacements. Both are direct memory. The PS5 maps direct
// memory at any number of addresses, which is what fastmem needs (each page of the PS2's RAM seen again in a 4 GiB
// area), and lets it be made executable afterwards, which it refuses at mapping time. How that works was found out by
// PS5SX2 (common/Linux/LnxHostSys.cpp in Swordpdf/PS5SX2, GPL-3.0) and this repository's probe (cores/pcsx2x6/probe).

#include "common/Assertions.h"
#include "common/BitUtils.h"
#include "common/Console.h"
#include "common/Error.h"
#include "common/HostSys.h"
#include "common/Threading.h"

#include "pcsx2/GS/GSExtra.h"

#include "cpuinfo.h"

#include <cerrno>
#include <csignal>
#include <ctime>
#include <mutex>
#include <pthread.h>
#include <unistd.h>

#include <ps5platform/kernel.h>

// Above the GPU's window (8 to 12 GiB): the driver's memory has to be in it, and a reservation without a hint fills it.
// (A hint of 64 GiB is refused: ChihiroStation.)
static constexpr uptr GPU_WINDOW = 0x200000000ull, GPU_WINDOW_END = 0x300000000ull;
static constexpr uptr AREA_HINT = GPU_WINDOW_END;
static constexpr size_t RESERVE_ALIGNMENT = 0x10000;
static constexpr size_t LARGE_PAGE = 0x200000;

static int KernelProt(const PageProtectionMode& mode)
{
	int prot = 0;
	if (mode.CanRead())
		prot |= PS5_KERNEL_PROT_CPU_READ;
	if (mode.CanWrite())
		prot |= PS5_KERNEL_PROT_CPU_WRITE;
	if (mode.CanExecute())
		prot |= PS5_KERNEL_PROT_CPU_EXEC | PS5_KERNEL_PROT_CPU_READ;
	return prot;
}

void HostSys::MemProtect(void* baseaddr, size_t size, const PageProtectionMode& mode)
{
	pxAssertMsg((size & (__pagesize - 1)) == 0, "Size is page aligned");

	const int rc = sceKernelMprotect(baseaddr, size, KernelProt(mode));
	if (rc < 0)
	{
		Console.Error("PS5: sceKernelMprotect(%p, %zu) failed: %#x", baseaddr, size, static_cast<unsigned>(rc));
		pxFail("sceKernelMprotect() failed");
	}
}

// ------------------------------------------------------------------------------------------------ direct memory

namespace
{
	struct DirectMemory
	{
		int64_t start;
		size_t size;
	};
} // namespace

static bool AllocateDirect(size_t size, DirectMemory* out)
{
	out->size = Common::AlignUpPow2(size, PS5_KERNEL_DIRECT_ALIGNMENT);
	const int rc = sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), out->size, LARGE_PAGE,
		PS5_KERNEL_DIRECT_TYPE_CPU, &out->start);
	if (rc < 0)
		Console.Error("PS5: %zu MiB of direct memory refused: %#x", out->size >> 20, static_cast<unsigned>(rc));
	return rc >= 0;
}

std::string HostSys::GetFileMappingName(const char* prefix)
{
	return prefix;
}

void* HostSys::CreateSharedMemory(const char* name, size_t size)
{
	DirectMemory memory;
	return AllocateDirect(size, &memory) ? new DirectMemory(memory) : nullptr;
}

void HostSys::DestroySharedMemory(void* ptr)
{
	DirectMemory* memory = static_cast<DirectMemory*>(ptr);
	sceKernelReleaseDirectMemory(memory->start, memory->size);
	delete memory;
}

size_t HostSys::GetRuntimePageSize()
{
	return PS5_KERNEL_PAGE_SIZE;
}

size_t HostSys::GetRuntimeCacheLineSize()
{
	return 64;
}

SharedMemoryMappingArea::SharedMemoryMappingArea(u8* base_ptr, size_t size, size_t num_pages)
	: m_base_ptr(base_ptr)
	, m_size(size)
	, m_num_pages(num_pages)
{
}

// The recompilers' code, the one mapping made without a file handle: released when it is unmapped
static u8* s_code_base = nullptr;
static DirectMemory s_code_memory;

SharedMemoryMappingArea::~SharedMemoryMappingArea()
{
	pxAssertRel(m_num_mappings == 0, "No mappings left");

	if (sceKernelMunmap(m_base_ptr, m_size) < 0)
		pxFailRel("Failed to release shared memory area");
}

std::unique_ptr<SharedMemoryMappingArea> SharedMemoryMappingArea::Create(size_t size, bool jit)
{
	pxAssertRel(Common::IsAlignedPow2(size, __pagesize), "Size is page aligned");

	void* base = reinterpret_cast<void*>(AREA_HINT);
	const int rc = sceKernelReserveVirtualRange(&base, size, 0, RESERVE_ALIGNMENT);
	if (rc < 0)
	{
		Console.Error("PS5: reserving %zu MiB of addresses failed: %#x", size >> 20, static_cast<unsigned>(rc));
		return nullptr;
	}

	Console.WriteLn("PS5: %zu MiB of addresses at %p", size >> 20, base);
	const uptr at = reinterpret_cast<uptr>(base);
	if (at < GPU_WINDOW_END && at + size > GPU_WINDOW)
		Console.Warning("PS5: they are in the GPU's window");
	return std::unique_ptr<SharedMemoryMappingArea>(
		new SharedMemoryMappingArea(static_cast<u8*>(base), size, size / __pagesize));
}

static bool MapDirect(void* at, size_t size, int prot, int64_t start)
{
	void* got = at;
	const int rc = sceKernelMapDirectMemory(&got, size, prot, PS5_KERNEL_MAP_FIXED, start, __pagesize);
	if (rc >= 0 && got == at)
		return true;

	static int s_logged = 0;
	if (s_logged++ < 8)
		Console.Error("PS5: mapping %zu KiB at %p failed: %#x", size >> 10, at, static_cast<unsigned>(rc));
	return false;
}

u8* SharedMemoryMappingArea::Map(void* file_handle, size_t file_offset, void* map_base, size_t map_size, const PageProtectionMode& mode)
{
	pxAssert(static_cast<u8*>(map_base) >= m_base_ptr && static_cast<u8*>(map_base) < (m_base_ptr + m_size));

	if (file_handle)
	{
		const DirectMemory* memory = static_cast<const DirectMemory*>(file_handle);
		if (!MapDirect(map_base, map_size, KernelProt(mode), memory->start + static_cast<int64_t>(file_offset)))
			return nullptr;
	}
	else
	{
		pxAssertRel(!s_code_base, "One code area");
		if (!AllocateDirect(map_size, &s_code_memory))
			return nullptr;

		const int rw = PS5_KERNEL_PROT_CPU_READ | PS5_KERNEL_PROT_CPU_WRITE;
		if (!MapDirect(map_base, map_size, rw, s_code_memory.start))
		{
			sceKernelReleaseDirectMemory(s_code_memory.start, s_code_memory.size);
			return nullptr;
		}
		const int rc = sceKernelMprotect(map_base, map_size, KernelProt(mode));
		if (rc < 0)
		{
			Console.Error("PS5: the code area can't be made executable: %#x", static_cast<unsigned>(rc));
			sceKernelMunmap(map_base, map_size);
			sceKernelReleaseDirectMemory(s_code_memory.start, s_code_memory.size);
			return nullptr;
		}
		s_code_base = static_cast<u8*>(map_base);
	}

	m_num_mappings++;
	return static_cast<u8*>(map_base);
}

bool SharedMemoryMappingArea::Unmap(void* map_base, size_t map_size, bool is_file)
{
	pxAssert(static_cast<u8*>(map_base) >= m_base_ptr && static_cast<u8*>(map_base) < (m_base_ptr + m_size));

	if (sceKernelMunmap(map_base, map_size) < 0)
		return false;

	// The addresses stay the area's
	void* again = map_base;
	if (sceKernelReserveVirtualRange(&again, map_size, PS5_KERNEL_MAP_FIXED, 0) < 0 || again != map_base)
		return false;

	if (map_base == s_code_base)
	{
		sceKernelReleaseDirectMemory(s_code_memory.start, s_code_memory.size);
		s_code_base = nullptr;
	}

	m_num_mappings--;
	return true;
}

// The GS's 4 MiB, seen again after its end so that a transfer can wrap around it
static DirectMemory s_gs_memory;

void* GSAllocateWrappedMemory(size_t size, size_t repeat)
{
	if (!AllocateDirect(size, &s_gs_memory))
		return nullptr;

	void* base = reinterpret_cast<void*>(AREA_HINT);
	if (sceKernelReserveVirtualRange(&base, size * repeat, 0, RESERVE_ALIGNMENT) >= 0)
	{
		const int rw = PS5_KERNEL_PROT_CPU_READ | PS5_KERNEL_PROT_CPU_WRITE;
		size_t mapped = 0;
		while (mapped < repeat && MapDirect(static_cast<u8*>(base) + mapped * size, size, rw, s_gs_memory.start))
			mapped++;
		if (mapped == repeat)
			return base;
		sceKernelMunmap(base, size * repeat);
	}

	Console.Error("PS5: the GS's memory can't be mapped");
	sceKernelReleaseDirectMemory(s_gs_memory.start, s_gs_memory.size);
	return nullptr;
}

void GSFreeWrappedMemory(void* ptr, size_t size, size_t repeat)
{
	if (!ptr)
		return;
	sceKernelMunmap(ptr, size * repeat);
	sceKernelReleaseDirectMemory(s_gs_memory.start, s_gs_memory.size);
}

// -------------------------------------------------------------------------------------------------- page faults

namespace PageFaultHandler
{
	static std::recursive_mutex s_exception_handler_mutex;
	static bool s_in_exception_handler = false;
	static bool s_installed = false;
	static struct sigaction s_previous_segv, s_previous_bus;

	static void SignalHandler(int sig, siginfo_t* info, void* ctx);
} // namespace PageFaultHandler

void PageFaultHandler::SignalHandler(int sig, siginfo_t* info, void* ctx)
{
	// The console's ucontext_t has 48 bytes before its registers that the SDK's doesn't (as in ChihiroStation and
	// NaomiStation)
	const mcontext_t& context = *reinterpret_cast<const mcontext_t*>(static_cast<const u8*>(ctx) + 64);
	void* const exception_address = reinterpret_cast<void*>(context.mc_addr);
	void* const exception_pc = reinterpret_cast<void*>(context.mc_rip);
	const bool is_write = (context.mc_err & 2) != 0;

	// Executing the handler concurrently from multiple threads wouldn't go down well.
	s_exception_handler_mutex.lock();

	// Prevent recursive exception filtering.
	HandlerResult result = HandlerResult::ExecuteNextHandler;
	if (!s_in_exception_handler)
	{
		s_in_exception_handler = true;
		result = HandlePageFault(exception_pc, exception_address, is_write);
		s_in_exception_handler = false;
	}

	s_exception_handler_mutex.unlock();

	// Resumes execution right where we left off (re-executes instruction that caused the fault).
	if (result == HandlerResult::ContinueExecution)
		return;

	// Not the emulator's: the app's crash handler, or the system's, sees it when the instruction faults again
	sigaction(sig, sig == SIGBUS ? &s_previous_bus : &s_previous_segv, nullptr);
}

bool PageFaultHandler::Install(Error* error)
{
	std::unique_lock lock(s_exception_handler_mutex);
	if (s_installed)
		return true; // (a second game in the same run)

	struct sigaction sa = {};
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = SA_SIGINFO | SA_NODEFER;
	sa.sa_sigaction = SignalHandler;
	// (FreeBSD reports a write to a read-only page as either, depending on its version)
	if (sigaction(SIGSEGV, &sa, &s_previous_segv) != 0 || sigaction(SIGBUS, &sa, &s_previous_bus) != 0)
	{
		Error::SetErrno(error, "sigaction() failed: ", errno);
		return false;
	}

	s_installed = true;
	return true;
}

bool PageFaultHandler::InstallSecondaryThread()
{
	return true;
}

// ------------------------------------------------------------------------------------------------ clock and system

u64 GetPhysicalMemory()
{
	return static_cast<u64>(sceKernelGetDirectMemorySize());
}

u64 GetAvailablePhysicalMemory()
{
	int64_t start = 0;
	size_t available = 0; // (the largest free block)
	const int rc = sceKernelAvailableDirectMemorySize(0, sceKernelGetDirectMemorySize(), PS5_KERNEL_DIRECT_ALIGNMENT,
		&start, &available);
	return rc < 0 ? 0 : available;
}

u64 GetTickFrequency()
{
	return 1000000000;
}

u64 GetCPUTicks()
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (static_cast<u64>(ts.tv_sec) * 1000000000ULL) + ts.tv_nsec;
}

std::string GetOSVersionString()
{
	return "PS5";
}

void Threading::Sleep(int ms)
{
	usleep(1000 * ms);
}

void Threading::SleepUntil(u64 ticks)
{
	const u64 now = GetCPUTicks();
	if (ticks <= now)
		return;

	const u64 left = ticks - now;
	const struct timespec ts = {static_cast<time_t>(left / 1000000000ULL), static_cast<long>(left % 1000000000ULL)};
	nanosleep(&ts, nullptr);
}

bool Common::InhibitScreensaver(bool inhibit)
{
	return true;
}

bool Common::PlaySoundAsync(const char* path)
{
	return false;
}

void Common::SetMousePosition(int x, int y)
{
}

bool Common::AttachMousePositionCb(std::function<void(int, int)> cb)
{
	return false;
}

void Common::DetachMousePositionCb()
{
}

// ------------------------------------------------------------------------------------------------ threads
//
// A std::thread has the console's default stack, which is small; PCSX2's expect a PC's. (ld.lld --wrap, in
// tools/build-pcsx2x6.sh: every pthread_create of the core comes here.)

extern "C" int __real_pthread_create(pthread_t*, const pthread_attr_t*, void* (*)(void*), void*);
extern "C" int __wrap_pthread_create(pthread_t* thread, const pthread_attr_t* attr, void* (*entry)(void*), void* arg)
{
	if (attr)
		return __real_pthread_create(thread, attr, entry, arg);

	pthread_attr_t large;
	pthread_attr_init(&large);
	pthread_attr_setstacksize(&large, 4 * 1024 * 1024);
	const int rc = __real_pthread_create(thread, &large, entry, arg);
	pthread_attr_destroy(&large);
	return rc;
}

// ------------------------------------------------------------------------------------------------ cpuinfo
//
// The processor is known (Zen 2, 8 cores with 2 threads each, in one cluster as far as threads are placed), so the
// library's search for it, which has no FreeBSD part, is left out. (constinit: MultiISA.cpp asks before main().)

extern "C" {

constinit struct cpuinfo_x86_isa cpuinfo_isa = [] {
	struct cpuinfo_x86_isa isa = {};
	isa.sse3 = isa.ssse3 = isa.sse4_1 = isa.sse4_2 = isa.sse4a = true;
	isa.avx = isa.avx2 = isa.fma3 = isa.f16c = isa.bmi = isa.bmi2 = isa.lzcnt = isa.popcnt = true;
	return isa;
}();

static struct cpuinfo_package s_package = {"AMD Zen 2 (PS5)", 0, 16, 0, 8, 0, 1};
static struct cpuinfo_cluster s_cluster = {};
static struct cpuinfo_core s_cores[8];
static struct cpuinfo_processor s_processors[16];
static struct cpuinfo_uarch_info s_uarch = {};

bool cpuinfo_initialize(void)
{
	static const bool done = [] {
		s_cluster.processor_count = 16;
		s_cluster.core_count = 8;
		s_cluster.package = &s_package;
		s_cluster.vendor = cpuinfo_vendor_amd;
		s_cluster.uarch = cpuinfo_uarch_zen2;
		s_uarch.uarch = cpuinfo_uarch_zen2;
		s_uarch.processor_count = 16;
		s_uarch.core_count = 8;
		for (u32 i = 0; i < 8; i++)
		{
			s_cores[i].processor_start = i * 2;
			s_cores[i].processor_count = 2;
			s_cores[i].core_id = i;
			s_cores[i].cluster = &s_cluster;
			s_cores[i].package = &s_package;
			s_cores[i].vendor = cpuinfo_vendor_amd;
			s_cores[i].uarch = cpuinfo_uarch_zen2;
		}
		for (u32 i = 0; i < 16; i++)
		{
			s_processors[i].smt_id = i & 1;
			s_processors[i].core = &s_cores[i / 2];
			s_processors[i].cluster = &s_cluster;
			s_processors[i].package = &s_package;
		}
		return true;
	}();
	return done;
}

const struct cpuinfo_processor* cpuinfo_get_processor(uint32_t index)
{
	return index < 16 ? &s_processors[index] : nullptr;
}

const struct cpuinfo_core* cpuinfo_get_core(uint32_t index)
{
	return index < 8 ? &s_cores[index] : nullptr;
}

const struct cpuinfo_cluster* cpuinfo_get_clusters(void)
{
	return &s_cluster;
}

const struct cpuinfo_package* cpuinfo_get_package(uint32_t index)
{
	return index == 0 ? &s_package : nullptr;
}

const struct cpuinfo_uarch_info* cpuinfo_get_uarch(uint32_t index)
{
	return index == 0 ? &s_uarch : nullptr;
}

uint32_t cpuinfo_get_processors_count(void)
{
	return 16;
}

uint32_t cpuinfo_get_cores_count(void)
{
	return 8;
}

uint32_t cpuinfo_get_clusters_count(void)
{
	return 1;
}

uint32_t cpuinfo_get_uarchs_count(void)
{
	return 1;
}

} // extern "C"
