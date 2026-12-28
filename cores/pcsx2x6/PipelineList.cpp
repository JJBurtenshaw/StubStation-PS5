// SystemStation - which GPU pipelines a game has used (PipelineList.h).
//
// A file is a header and the pipelines' selectors, 32 bytes each. The header says which renderer they are for: raise
// VERSION when an update of PCSX2X6 changes GSDeviceVK::PipelineSelector or what is in it, and make the bundled lists
// (lists/) again. A selector that no longer means anything only costs the time to make a pipeline that nothing uses.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "PipelineList.h"

#include "common/Console.h"
#include "common/FileSystem.h"

#include <cstring>
#include <mutex>
#include <optional>
#include <set>

namespace PipelineList
{
	static constexpr char MAGIC[8] = {'S', 'Y', 'S', 'P', 'I', 'P', 'E', 'S'};
	static constexpr u32 VERSION = 1;

	struct Header
	{
		char magic[8];
		u32 version;
		u32 entry_size;
	};

	static std::mutex s_mutex;
	static std::string s_saved, s_bundled;
	static std::vector<Entry> s_entries;
	static std::set<Entry> s_known;
	static bool s_changed = false;

	static void Read(const std::string& path)
	{
		const std::optional<std::vector<u8>> data =
			path.empty() ? std::nullopt : FileSystem::ReadBinaryFile(path.c_str());
		Header header;
		if (!data.has_value() || data->size() < sizeof(header))
			return;
		std::memcpy(&header, data->data(), sizeof(header));
		if (std::memcmp(header.magic, MAGIC, sizeof(MAGIC)) != 0 || header.version != VERSION || header.entry_size != sizeof(Entry))
		{
			Console.Warning("The list of pipelines %s is another version's", path.c_str());
			return;
		}
		for (size_t at = sizeof(header); at + sizeof(Entry) <= data->size(); at += sizeof(Entry))
		{
			Entry entry;
			std::memcpy(entry.data(), data->data() + at, sizeof(entry));
			if (s_known.insert(entry).second)
				s_entries.push_back(entry);
		}
	}
} // namespace PipelineList

void PipelineList::SetFiles(std::string saved, std::string bundled)
{
	std::lock_guard lock(s_mutex);
	s_saved = std::move(saved);
	s_bundled = std::move(bundled);
	s_entries.clear();
	s_known.clear();
	s_changed = false;
}

std::vector<PipelineList::Entry> PipelineList::Load()
{
	std::lock_guard lock(s_mutex);
	if (s_entries.empty())
	{
		Read(s_saved);
		Read(s_bundled);
	}
	return s_entries;
}

void PipelineList::Add(const Entry& entry)
{
	std::lock_guard lock(s_mutex);
	if (s_known.insert(entry).second)
	{
		s_entries.push_back(entry);
		s_changed = true;
	}
}

void PipelineList::Save()
{
	std::vector<u8> data;
	std::string path;
	{
		std::lock_guard lock(s_mutex);
		if (!s_changed || s_saved.empty())
			return;
		s_changed = false;
		path = s_saved;
		Header header = {{}, VERSION, sizeof(Entry)};
		std::memcpy(header.magic, MAGIC, sizeof(MAGIC));
		data.resize(sizeof(header) + s_entries.size() * sizeof(Entry));
		std::memcpy(data.data(), &header, sizeof(header));
		std::memcpy(data.data() + sizeof(header), s_entries.data(), s_entries.size() * sizeof(Entry));
	}

	// (the app may be closed at any moment)
	const std::string part = path + ".part";
	if (!FileSystem::WriteBinaryFile(part.c_str(), data.data(), data.size()) ||
		!FileSystem::RenamePath(part.c_str(), path.c_str()))
	{
		Console.Error("Can't write the list of pipelines %s", path.c_str());
	}
}
