// SystemStation - MAME's CHDs of these games' discs and hard disks (src/mame/namco/namcops2.cpp): the set that names each, the
// CHD's own name (<set>/<name>.chd in a chds folder) and the game's number. For a game whose own image is missing or damaged.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "MediaFinder.h"

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace MameDiscs
{
	struct Disc
	{
		const char* number;
		const char* set;
		const char* name;
	};

	// A game's best first: the parent set's, a bootleg's last
	static constexpr Disc DISCS[] = {
		{"NM00001", "rrvac", "rrv1-a"},
		{"NM00001", "rrvac2", "rrv1-a"},
		{"NM00001", "rrvac1", "rrv1-a"},
		{"NM00002", "bldyr3b", "bldyr3b"},
		{"NM00003", "vnight", "vpn1cd0"},
		{"NM00004", "tekken4", "tef1dvd0"},
		{"NM00004", "tekken4a", "tef1dvd0"},
		{"NM00004", "tekken4b", "tef1dvd0"},
		{"NM00004", "tekken4c", "tef1dvd0"},
		{"NM00005", "wanganmr", "wmr1-a"},
		{"NM00006", "scptour", "scp1cd0"},
		{"NM00007", "soulclb2", "sc21-dvd0d"},
		{"NM00007", "soulcl2a", "sc21-dvd0d"},
		{"NM00007", "soulcl2b", "sc21-dvd0d"},
		{"NM00007", "soulcl2w", "sc21-dvd0b"},
		{"NM00008", "wanganmd", "wmn1-a"},
		{"NM00009", "netchu02c", "npy1cd0c"},
		{"NM00009", "netchu02b", "npy1cd0b"},
		{"NM00010", "batlgr3", "batlgr3"},
		{"NM00011", "prdgp03", "pr21dvd0"},
		{"NM00012", "timecrs3", "tst1dvd0"},
		{"NM00012", "timecrs3e", "tst1dvd0"},
		{"NM00012", "timecrs3u", "tst1dvd0"},
		{"NM00013", "zgundm", "zga1dvd0"},
		{"NM00016", "zoidsinf", "zoidsinf"},
		{"NM00017", "zgundmdx", "zdx1dvd0"},
		{"NM00018", "fghtjam", "jam1-dvd0"},
		{"NM00019", "tekken51", "te51-dvd0"},
		{"NM00019", "tekken51b", "te51-dvd0"},
		{"NM00021", "cobrata", "cbr1-ha"},
		{"NM00023", "taiko7", "tk71dvd0"},
		{"NM00024", "gundzaft", "sed1dvd0"},
		{"NM00025", "zoidiexp", "zoidsinf-ex-plus-ver2-10"},
		{"NM00026", "tekken5d", "ted1dvd0b"},
		{"NM00027", "superdbz", "db1"},
		{"NM00029", "kinniku", "kn1-b"},
		{"NM00030", "qgundam", "qg1"},
		{"NM00031", "soulclb3", "sc31001-na-dvd0-b"},
		{"NM00031", "soulclb3a", "sc31001-na-dvd0-b"},
		{"NM00031", "soulclb3b", "sc31001-na-dvd0-a"},
		{"NM00032", "timecrs4", "tsf1-ha"},
		{"NM00032", "timecrs4j", "tsf1-ha"},
		{"NM00033", "taiko8", "tk8100-1-na-dvd0-a"},
		{"NM00035", "yuyuhaku", "yh1"},
		{"NM00036", "minnadk", "znt150-1-na-dvd0-b"},
		{"NM00037", "sukuinuf", "hm-in2"},
		{"NM00038", "taiko9", "tk9100-1-na-dvd0-a"},
		{"NM00039", "motogp", "mgp1004-na-hdd0-a"},
		{"NM00040", "kinniku2", "kn2"},
		{"NM00041", "taiko10", "tk10100-1-na-dvd0-a"},
		{"NM00042", "sbxc", "bax1_dvd0"},
		{"NM00043", "gdvsgd", "gvs1dvd0b"},
		{"NM00044", "taiko11", "t11100-1-na-dvd0-a"},
		{"NM00047", "acedriv3", "adt1005-na-hdd0a"},
		{"NM00048", "fateulc", "fud-hdd0-a"},
		{"NM00048", "fateulcb", "fateulcb"},
		{"NM00052", "gdvsgdnx", "gnx100-1na-a"},
	};

	// Where a dongle's game may be under a folder of games or of CHDs, the best first: the disc of the dongle's version, if it
	// is a later one than A (npy1cd0b for a Ver.B), then as listed; in the set's folder, in another set's of the game (a
	// merged collection keeps a clone's CHD in its parent's: netchu02c/npy1cd0b.chd), or by itself.
	inline std::vector<std::string> Paths(std::string_view dongle)
	{
		const std::string number = MediaFinder::GameNumber(dongle);
		const char version = MediaFinder::ReadDumpName(dongle).version;
		std::vector<const Disc*> discs;
		for (const Disc& disc : DISCS)
		{
			if (number == disc.number && !(MediaFinder::OwnDiscOnly(number) && MediaFinder::Upper(disc.name).back() != version))
				discs.push_back(&disc);
		}
		std::stable_partition(discs.begin(), discs.end(), [version](const Disc* disc) {
			return version != 'A' && MediaFinder::Upper(disc->name).back() == version;
		});
		std::vector<std::string> paths;
		for (const Disc* disc : discs)
		{
			const std::string file = std::string(disc->name) + ".chd";
			std::vector<std::string> places = {std::string(disc->set) + "/" + file};
			for (const Disc& other : DISCS)
			{
				if (number == other.number)
					places.push_back(std::string(other.set) + "/" + file);
			}
			places.push_back(file);
			for (const std::string& path : places)
			{
				if (std::find(paths.begin(), paths.end(), path) == paths.end())
					paths.push_back(path);
			}
		}
		return paths;
	}
} // namespace MameDiscs
