// SPDX-License-Identifier: GPL-3.0+
// How far along the reading of a zipped image is as its index is made, in time and not in bytes: the empty end of a hard
// disk's image is a small part of the file (4 MB for 4 GB) and a large part of the work, so a bar that counts the
// file's bytes stands still near its end.
#pragma once

#include "common/FileSystem.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <string>

class IndexProgress
{
public:
	// Looks at the file in places spread over it. An empty stretch is deflated to one byte over and over
	void Open(const std::string& path, s64 size)
	{
		m_size = std::max<s64>(size, 1);
		m_empty.fill(false);
		m_cost = {1.0 / 80e6, 1.0 / 1.2e6}; // guesses, until some of each is read
		m_bytes = {};
		m_time = {};
		m_last_in = m_last_out = 0;
		m_fraction = 0.0;
		if (std::FILE* file = FileSystem::OpenCFile(path.c_str(), "rb"))
		{
			std::setvbuf(file, nullptr, _IONBF, 0);
			unsigned char bytes[256];
			for (int i = 0; i < PLACES; i++)
			{
				if (FileSystem::FSeek64(file, m_size * (2 * i + 1) / (2 * PLACES), SEEK_SET) != 0 ||
					std::fread(bytes, sizeof(bytes), 1, file) != 1)
					continue;
				int same = 0;
				for (size_t b = 1; b < sizeof(bytes); b++)
					same += bytes[b] == bytes[b - 1];
				m_empty[i] = same > 200;
			}
			std::fclose(file);
		}
		m_start = m_last = Clock::now();
	}

	// `in` of the file's bytes are read and `out` bytes came of them
	void Read(s64 in, s64 out)
	{
		const Clock::time_point now = Clock::now();
		if (const s64 bytes = in - m_last_in; bytes > 0)
		{
			const int kind = (out - m_last_out) / bytes > 200;
			m_bytes[kind] += bytes;
			m_time[kind] += Seconds(now - m_last);
			if (m_bytes[kind] >= (kind ? 256 * 1024 : 4 * 1024 * 1024))
				m_cost[kind] = m_time[kind] / m_bytes[kind];
		}
		m_last_in = in;
		m_last_out = out;
		m_last = now;

		m_left = 0.0;
		const double place = static_cast<double>(m_size) / PLACES;
		for (int i = 0; i < PLACES; i++)
			m_left += std::clamp((i + 1) * place - in, 0.0, place) * m_cost[m_empty[i]];
		const double spent = Seconds(now - m_start);
		m_fraction = std::max(m_fraction, spent / std::max(spent + m_left, 0.001)); // never back
	}

	double Fraction() const { return m_fraction; }
	double SecondsLeft() const { return m_left; }

private:
	using Clock = std::chrono::steady_clock;
	static double Seconds(Clock::duration time) { return std::chrono::duration<double>(time).count(); }

	static constexpr int PLACES = 256;
	std::array<bool, PLACES> m_empty{};
	std::array<double, 2> m_cost{}, m_bytes{}, m_time{}; // of the file's bytes: [0] with something in them, [1] empty
	Clock::time_point m_start, m_last;
	s64 m_size = 1, m_last_in = 0, m_last_out = 0;
	double m_fraction = 0.0, m_left = 0.0;
};
