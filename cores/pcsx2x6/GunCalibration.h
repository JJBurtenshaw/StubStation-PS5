// SystemStation - Time Crisis 3's gun calibration. The game keeps five raw gun positions (the picture's middle, then its
// top left, top right, bottom right and bottom left targets) and works out where a shot lands from them. A game that has
// never been calibrated has a real cabinet's, for a camera beside the screen, and its shots land far from where the gun
// boards' positions here (ACJV's TwoTierTC3: 640 across, 448 up) point. These are put in their place wherever they are:
// in the game's own table, in its settings and in the board's saved memory. Values someone has calibrated stay.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "DEV9/ACSRAM.h"
#include "Memory.h"

#include <algorithm>
#include <climits>
#include <cstring>

namespace GunCalibration
{
	// the targets are at (320, 112), (90, 42), (550, 42), (550, 182) and (90, 182) of 640x224
	static constexpr u16 CABINET[10] = {490, 195, 245, 135, 725, 130, 680, 230, 300, 225};
	static constexpr u16 OURS[10] = {320, 224, 90, 364, 550, 364, 550, 84, 90, 84};

	inline u32 Replace(u8* data, size_t size)
	{
		u32 first, found = 0;
		std::memcpy(&first, CABINET, sizeof(first));
		for (size_t at = 0; at + sizeof(CABINET) <= size; at += sizeof(first))
		{
			u32 word;
			std::memcpy(&word, data + at, sizeof(word));
			if (word != first || std::memcmp(data + at, CABINET, sizeof(CABINET)) != 0)
				continue;
			std::memcpy(data + at, OURS, sizeof(OURS));
			found++;
		}
		return found;
	}

	// The saved memory's two copies of the settings, each with the sum of its bytes after it
	inline void ReplaceSaved()
	{
		static constexpr size_t COPIES[2] = {0x4, 0x194}, SIZE = 0x18c;
		for (const size_t copy : COPIES)
		{
			u8* const data = ACSRAM::buffer + copy;
			const auto sum = [data]() {
				u32 total = 0;
				for (size_t i = 0; i < SIZE; i++)
					total += data[i];
				return total;
			};
			u32 stored;
			std::memcpy(&stored, data + SIZE, sizeof(stored));
			if (stored != sum() || !Replace(data, SIZE))
				continue;
			stored = sum();
			std::memcpy(data + SIZE, &stored, sizeof(stored));
		}
	}

	// Before each frame of the game, on the CPU thread. `loaded`: a state has just been loaded.
	inline void Update(bool loaded)
	{
		static constexpr size_t PROGRAM = 4 * _1mb; // the game's table is in it
		static constexpr size_t MEMORY = 32 * _1mb; // its settings are in the first 32 MB
		static constexpr int SETTLED = 60;          // frames until a copy the game was just making is there as well
		static int s_again = -1;                    // -1: the game's program isn't in memory yet
		static bool s_saved = false;
		if (!s_saved || loaded)
		{
			ReplaceSaved();
			s_saved = true;
		}
		if (loaded)
			s_again = 0;
		if (s_again < 0 && Replace(eeMem->Main, PROGRAM))
			s_again = SETTLED;
		else if (s_again >= 0 && s_again-- == 0)
		{
			Replace(eeMem->Main, MEMORY);
			s_again = INT_MAX;
		}
	}
} // namespace GunCalibration
