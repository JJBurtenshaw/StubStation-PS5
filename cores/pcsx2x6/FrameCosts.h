// SystemStation - what a frame that took long was doing, for the core's log (pcsx2x6_libretro.cpp): time spent
// recompiling, waiting for the disc and for the flash memory's file, and making the GPU's pipelines. Added up by the emulator's threads, taken once a
// frame by retro_run.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "common/Pcsx2Defs.h"

#include <atomic>
#include <chrono>

namespace FrameCosts
{
	struct Cost
	{
		std::atomic<u32> microseconds{0}, count{0};
		std::atomic<int> depth{0}; // (a VU block's compilation compiles those it leads to)
	};

	inline Cost code, disc, flash, pipelines;

	class Timer
	{
	public:
		explicit Timer(Cost& cost)
			: m_cost(cost)
			, m_outer(cost.depth.fetch_add(1, std::memory_order_relaxed) == 0)
		{
			if (m_outer)
				m_start = std::chrono::steady_clock::now();
		}
		~Timer()
		{
			m_cost.depth.fetch_sub(1, std::memory_order_relaxed);
			m_cost.count.fetch_add(1, std::memory_order_relaxed);
			if (m_outer)
			{
				const auto took = std::chrono::steady_clock::now() - m_start;
				m_cost.microseconds.fetch_add(
					static_cast<u32>(std::chrono::duration_cast<std::chrono::microseconds>(took).count()), std::memory_order_relaxed);
			}
		}
		Timer(const Timer&) = delete;
		Timer& operator=(const Timer&) = delete;

	private:
		Cost& m_cost;
		std::chrono::steady_clock::time_point m_start;
		bool m_outer;
	};
} // namespace FrameCosts
