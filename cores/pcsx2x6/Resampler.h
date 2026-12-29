// SystemStation - sound at the host's rate. A System 256's SPU2 makes 64000 samples a second (its IOP's clock / 768) and
// a Super System 256's 72000, against the 48000 of a System 246 and of the app.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "common/Pcsx2Defs.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>
#include <vector>

// From one whole rate to another, stereo: a windowed sinc in as many phases as the ratio has (3 for 64000 to 48000), so
// the ratio is exact and nothing drifts.
class Resampler
{
public:
	/// Forgets the sound so far when a rate is new
	void SetRates(u32 from, u32 to)
	{
		if (from == m_from && to == m_to)
			return;
		m_from = from;
		m_to = to;
		const u32 divisor = std::gcd(from, to);
		m_phases = to / divisor;
		m_step = from / divisor;
		m_phase = 0;
		m_history.assign(TAPS * 2, 0.0f);

		// Up to 0.45 of the lower rate (21.6 kHz), and the window's slope after that
		const double cutoff = 0.45 * std::min(1.0, static_cast<double>(to) / from) * 2.0;
		m_filter.resize(static_cast<size_t>(m_phases) * TAPS);
		for (u32 phase = 0; phase < m_phases; phase++)
		{
			double sum = 0.0;
			for (u32 tap = 0; tap < TAPS; tap++)
			{
				const double at = static_cast<double>(tap) - (TAPS / 2 - 1) - static_cast<double>(phase) / m_phases;
				const double x = std::numbers::pi * at * cutoff;
				const double w = std::numbers::pi * at / (TAPS / 2);
				const double window = std::abs(at) >= TAPS / 2 ? 0.0 : 0.42 + 0.5 * std::cos(w) + 0.08 * std::cos(2.0 * w);
				const double value = (std::abs(x) < 1e-9 ? 1.0 : std::sin(x) / x) * window;
				m_filter[static_cast<size_t>(phase) * TAPS + tap] = static_cast<float>(value);
				sum += value;
			}
			for (u32 tap = 0; tap < TAPS; tap++)
				m_filter[static_cast<size_t>(phase) * TAPS + tap] /= static_cast<float>(sum);
		}
	}

	/// Appends what `frames` of `in` make to `out` (not cleared)
	void Run(const float* in, u32 frames, std::vector<float>* out)
	{
		if (m_from == m_to)
		{
			out->insert(out->end(), in, in + static_cast<size_t>(frames) * 2);
			return;
		}
		m_history.insert(m_history.end(), in, in + static_cast<size_t>(frames) * 2);
		const size_t have = m_history.size() / 2;
		size_t at = 0;
		while (at + TAPS <= have)
		{
			const float* const filter = &m_filter[static_cast<size_t>(m_phase) * TAPS];
			const float* const samples = &m_history[at * 2];
			float left = 0.0f, right = 0.0f;
			for (u32 tap = 0; tap < TAPS; tap++)
			{
				left += samples[tap * 2] * filter[tap];
				right += samples[tap * 2 + 1] * filter[tap];
			}
			out->push_back(left);
			out->push_back(right);
			m_phase += m_step;
			at += m_phase / m_phases;
			m_phase %= m_phases;
		}
		// (a step is under two frames, and TAPS - 1 at least are left)
		const size_t used = std::min(at, have);
		m_history.erase(m_history.begin(), m_history.begin() + static_cast<std::ptrdiff_t>(used * 2));
	}

private:
	static constexpr u32 TAPS = 48;

	u32 m_from = 0, m_to = 0;
	u32 m_phases = 1, m_step = 1, m_phase = 0;
	std::vector<float> m_filter, m_history;
};
