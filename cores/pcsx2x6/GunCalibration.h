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
#include <iterator>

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

	// Vampire Night's: the raw positions of its Sys246gun camera board at the same five targets, here (0, 0), (-230, 140),
	// (230, 140), (230, -140) and (-230, -140) from the middle of 640x448, the second gun's after the first's. ACJV's CameraVN
	// has the picture in the middle 71.875% by 62.5% of what the camera sees. With a cabinet's, shots land some 60 lines too
	// high. The middle is exactly halfway, or the game's arithmetic loses its way in floating point. The game works with a copy in floating point as well, made as a stage starts.
	static constexpr u16 CAMERAS[2][10] = {
		{0x8334, 0x6cd4, 0x3f76, 0xa3c2, 0xcb3a, 0x9f9c, 0xd536, 0x2c91, 0x2f10, 0x2d9b},
		{0x84a2, 0x68ae, 0x3f76, 0xa2b8, 0xc9cd, 0x9f9c, 0xd536, 0x2c91, 0x2fc6, 0x2d9b}};
	static constexpr u16 PICTURE[10] = {32768, 32768, 15840, 45568, 49696, 45568, 49696, 19968, 15840, 19968};

	inline u32 ReplaceCameras(u8* data, size_t size)
	{
		u32 found = 0;
		for (const auto& camera : CAMERAS)
		{
			u32 first;
			std::memcpy(&first, camera, sizeof(first));
			for (size_t at = 0; at + sizeof(camera) <= size; at += sizeof(u16)) // the second gun's isn't on a word
			{
				u32 word;
				std::memcpy(&word, data + at, sizeof(word));
				if (word != first || std::memcmp(data + at, camera, sizeof(camera)) != 0)
					continue;
				std::memcpy(data + at, PICTURE, sizeof(PICTURE));
				found++;
			}
		}
		return found;
	}

	// The table is replaced as soon as the game's program is in memory, before it is copied to the settings of a board that
	// has none. Settings read from the board's saved memory are looked for again as the game gets going.
	inline void UpdateCamera(bool loaded)
	{
		static constexpr size_t PROGRAM = 8 * _1mb; // its table and its settings
		static constexpr int AGAIN[] = {5, 15, 30, 60, 120, 300, 600};
		static int s_frames = -1; // since the table was replaced; -1: the game's program isn't in memory yet
		if (loaded)
			s_frames = 0;
		if (s_frames < 0)
		{
			if (ReplaceCameras(eeMem->Main, PROGRAM))
				s_frames = 0;
			return;
		}
		if (s_frames <= AGAIN[std::size(AGAIN) - 1])
		{
			s_frames++;
			if (loaded || std::find(std::begin(AGAIN), std::end(AGAIN), s_frames) != std::end(AGAIN))
				ReplaceCameras(eeMem->Main, PROGRAM);
		}
	}
} // namespace GunCalibration
