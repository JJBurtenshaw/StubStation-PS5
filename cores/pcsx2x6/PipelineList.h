// SystemStation - which GPU pipelines a game has used, kept between runs so that they are made while it loads and not in
// the middle of a fight. See PipelineList.cpp.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <string>
#include <vector>

#include "common/Pcsx2Defs.h"

namespace PipelineList
{
	using Entry = std::array<u8, 32>; // (GSDeviceVK::PipelineSelector, as it is)

	/// Before the renderer opens: the game's saved list, and the one that comes with the app (it may not exist)
	void SetFiles(std::string saved, std::string bundled);

	// On the GS thread:
	/// Both lists, each pipeline once
	std::vector<Entry> Load();
	/// One that was made during play
	void Add(const Entry& entry);

	/// Writes the list if it has grown. Any thread, one at a time.
	void Save();
} // namespace PipelineList
