// SystemStation - which disc or hard disk image goes with a dongle, by their files' names. A folder of a game's whole set
// has several of each: "NM00019 TE53, Ver.B2 a026051307467a.bin.gz" beside "NM00019 TE51 DVD0B [Ver.5.1] (DVD-ROM).iso.gz"
// and "NM00019 TE52 DVD0B [Ver.5.1] (DVD-ROM).iso.gz".
// A name without a number can be the game's title instead: "Ridge Racer V - Arcade Battle (Japan) (Rev A).cue".
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace MediaFinder
{
	inline bool IsDigit(char c) { return c >= '0' && c <= '9'; }
	inline bool IsLetter(char c) { return c >= 'A' && c <= 'Z'; }

	inline std::string Upper(std::string_view text)
	{
		std::string upper(text);
		std::transform(upper.begin(), upper.end(), upper.begin(),
			[](char c) { return static_cast<char>(std::toupper(static_cast<unsigned char>(c))); });
		return upper;
	}

	// "NM00004" from a file's name, or nothing. Technic Beat's dongle says NM00003, Vampire Night's number: PCSX2X6 calls
	// it NM10003 (src/core/system246_games.c does the same).
	inline std::string GameNumber(std::string_view name)
	{
		const std::string upper = Upper(name.substr(0, 12));
		if (upper.size() < 7 || upper.compare(0, 2, "NM") != 0 || !std::all_of(upper.begin() + 2, upper.begin() + 7, IsDigit) ||
			(upper.size() > 7 && IsDigit(upper[7])))
			return {};
		const std::string number = upper.substr(0, 7);
		return (number == "NM00003" && upper.size() >= 11 && upper.compare(8, 3, "TNB") == 0) ? "NM10003" : number;
	}

	// What a dump's name says after the game's number
	struct DumpName
	{
		std::string set; // TE53, DOL1401
		char version = 'A'; // Ver.B2, DVD0B, NA-DVD0-B, MPRO-C: a first one often has no letter
		double release = 0; // [Ver.5.1]
		bool station = false, tower = false, entry = false; // the parts of a cabinet that each have their own program
		bool updater = false; // a disc for the cabinet's other boards, not the game's
	};

	inline DumpName ReadDumpName(std::string_view name)
	{
		DumpName dump;
		const std::string upper = Upper(name.substr(std::min<size_t>(name.size(), 7)));
		const auto has = [&upper](const char* text) { return upper.find(text) != std::string::npos; };
		size_t start = 0;
		while (start < upper.size() && !IsDigit(upper[start]) && !IsLetter(upper[start]))
			start++;
		size_t end = start;
		while (end < upper.size() && (IsDigit(upper[end]) || IsLetter(upper[end])))
			end++;
		dump.set = upper.substr(start, end - start);

		for (const std::string_view before : {"VER.", "DVD0", "HDD0", "CD0", "MPRO"})
		{
			size_t at = upper.find(before);
			if (at == std::string::npos)
				continue;
			at += before.size();
			if (at < upper.size() && upper[at] == '-')
				at++;
			// a letter by itself: not the name's next word
			if (at < upper.size() && IsLetter(upper[at]) && (at + 1 == upper.size() || !IsLetter(upper[at + 1])))
			{
				dump.version = upper[at];
				break;
			}
		}
		const size_t release = upper.find("[VER.");
		if (release != std::string::npos)
			dump.release = std::strtod(upper.c_str() + release + 5, nullptr);

		dump.station = has("STATION") || has("-ST-");
		dump.tower = has("TOWER") || has("-CT-");
		dump.entry = has("ENTRY");
		dump.updater = has("UPDATER");
		return dump;
	}

	// How well a file's kind reads: a CHD, then an image as it is (a CD's .bin by its .cue), then a gzipped one. 0: not a disc's or hard disk's image
	inline int MediaKind(std::string_view name)
	{
		const std::string upper = Upper(name);
		const auto ends = [&upper](std::string_view with) {
			return upper.size() > with.size() && upper.compare(upper.size() - with.size(), with.size(), with) == 0;
		};
		return ends(".CHD") ? 3 : (ends(".ISO") || ends(".IMG") || ends(".CUE")) ? 2 : (ends(".ISO.GZ") || ends(".IMG.GZ")) ? 1 : 0;
	}

	// Whether a game's dongle plays its own version's disc only: Netchuu! Pro Baseball 2002's Ver.B freezes on CD0C, as it reads
	// where only CD0B has sectors
	inline bool OwnDiscOnly(std::string_view number) { return number == "NM00009"; }

	// The game's image among a folder's file names, or -1. In order: one for the dongle's part of the cabinet; the one whose
	// set is the most like the dongle's, or the nearest before it (TE53 has none of its own: Tekken 5.1's TE52, not TE51);
	// the dongle's version, if it is a later one than A; the newest; the one that reads best; the first by name.
	inline int Find(std::string_view dongle, const std::vector<std::string>& names)
	{
		const std::string number = GameNumber(dongle);
		const DumpName wanted = ReadDumpName(dongle);
		using Score = std::tuple<int, int, int, int, double, char, int>;
		Score best_score{};
		int best = -1;
		for (size_t i = 0; i < names.size(); i++)
		{
			const int kind = MediaKind(names[i]);
			if (number.empty() || !kind || GameNumber(names[i]) != number)
				continue;
			const DumpName disc = ReadDumpName(names[i]);
			if (disc.updater || (OwnDiscOnly(number) && disc.version != wanted.version))
				continue;

			const bool same_part = (wanted.station && disc.station) || (wanted.tower && disc.tower);
			const bool other_part = !same_part && ((wanted.station || wanted.tower) && (disc.station || disc.tower));
			const int part = (other_part || disc.entry != wanted.entry) ? 0 : 1;
			const size_t shorter = std::min(wanted.set.size(), disc.set.size());
			const int same = static_cast<int>(
				std::mismatch(wanted.set.begin(), wanted.set.begin() + shorter, disc.set.begin()).first - wanted.set.begin());
			int near = 0;
			if (same < static_cast<int>(shorter) && IsDigit(wanted.set[same]) && IsDigit(disc.set[same]) && disc.set[same] < wanted.set[same])
				near = disc.set[same] - '0' + 1;
			const int version = (wanted.version != 'A' && disc.version == wanted.version) ? 1 : 0;
			const Score score{part, same, near, version, disc.release, disc.version, kind};
			if (best < 0 || score > best_score || (score == best_score && names[i] < names[best]))
			{
				best = static_cast<int>(i);
				best_score = score;
			}
		}
		return best;
	}

	// A title's letters and digits, up to its first bracket: what follows is the region and revision
	inline std::string TitleKey(std::string_view name)
	{
		std::string key;
		for (const char c : Upper(name.substr(0, name.find_first_of("(["))))
		{
			if (IsDigit(c) || IsLetter(c) || static_cast<unsigned char>(c) >= 0x80)
				key += c;
		}
		return key;
	}

	// The game's image among files named by its title, or -1: the dongle's version, then the newest, then as in Find
	inline int FindByTitle(std::string_view dongle, std::string_view title, const std::vector<std::string>& names)
	{
		const char wanted = ReadDumpName(dongle).version;
		using Score = std::tuple<int, char, int>;
		Score best_score{};
		int best = -1;
		for (size_t i = 0; i < names.size(); i++)
		{
			const int kind = MediaKind(names[i]);
			if (!kind || !GameNumber(names[i]).empty())
				continue;
			const std::string upper = Upper(names[i]);
			std::string_view stem = upper;
			if (stem.ends_with(".GZ"))
				stem.remove_suffix(3);
			stem.remove_suffix(4);
			if (TitleKey(title).empty() || TitleKey(stem) != TitleKey(title))
				continue;
			const size_t at = upper.find("(REV ");
			const char version = (at != std::string::npos && at + 5 < upper.size() && IsLetter(upper[at + 5])) ? upper[at + 5] : 'A';
			const Score score{(wanted != 'A' && version == wanted) ? 1 : 0, version, kind};
			if (best < 0 || score > best_score || (score == best_score && names[i] < names[best]))
			{
				best = static_cast<int>(i);
				best_score = score;
			}
		}
		return best;
	}

	// The first file a .cue names (these games' CDs have one track), or nothing
	inline std::string CueFile(std::string_view cue)
	{
		size_t start = 0;
		while (start < cue.size())
		{
			const size_t end = std::min(cue.find_first_of("\r\n", start), cue.size());
			std::string_view line = cue.substr(start, end - start);
			start = end + 1;
			line.remove_prefix(std::min(line.find_first_not_of(" \t\xEF\xBB\xBF"), line.size()));
			if (Upper(line.substr(0, 5)) != "FILE ")
				continue;
			line.remove_prefix(5);
			const size_t open = line.find('"');
			if (open != std::string_view::npos)
				return std::string(line.substr(open + 1, line.find('"', open + 1) - open - 1));
			return std::string(line.substr(0, line.find_last_of(' ')));
		}
		return {};
	}
} // namespace MediaFinder
