#!/usr/bin/env python3
# KonamiStation's title screens and in-game pictures (src/core/konami_art.inc): for each set of src/core/konami_games.c,
# the files libretro-thumbnails keeps of it in its "MAME" folder, or else in "FBNeo - Arcade Games" (Named_Titles,
# Named_Snaps), matched by the set's name in full in MAME's source. The app downloads just those, when the shelf or Details
# shows the game (src/covers.c, src/art.c).
#
#   MAME_SOURCE=<MAME's source> python3 tools/make-konami-art.py          (rerun now and then for new pictures)
#
# A set without pictures of its own gets another version's. What neither folder has comes from ArcadeDB, by the set's name, for
# the games listed below alone. The games without any are listed at the end.
#
# SPDX-License-Identifier: GPL-3.0-or-later
import os
import pathlib
import re
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
MAME = pathlib.Path(os.environ.get("MAME_SOURCE", ROOT / "third_party/mame"))
REPOS = ["MAME", "FBNeo_-_Arcade_Games"]  # (the order of the app's KONAMI_ART_REPOS; 2 is ArcadeDB, the file a set)
KINDS = ["Named_Titles", "Named_Snaps"]
# ArcadeDB's pictures, looked at one by one (2026-12): a game's set -> the sets whose title screen and in-game picture are
# good ("": none). The other games' there are black frames, startup checks and error screens (Jurassic Park III, Tsurugi,
# Mocap Boxing...).
ARCADEDB = {"thunderhu": ("thunderhu", "thunderhu"), "thunderh": ("thunderh", "thunderh"), "racingj": ("racingj", ""),
            "racingj2": ("racingj2", ""), "gradius4u": ("gradius4u", "gradius4u"), "gradius4": ("gradius4", "gradius4"),
            "sscope": ("sscopeub", ""), "sscope2": ("sscope2eb", "sscope2a"), "gticlub2": ("", "gticlub2"),
            "xtrial": ("xtrial", "xtrial"), "p911ud": ("p911ud", "p911ud"), "p911": ("p911", "p911"),
            "sscopex": ("sscopex", ""), "totlvice": ("totlvice", "totlvice"), "evilngt": ("evilngt", "evilngt"),
            "polystar": ("polystar", "polystar"), "winspike": ("winspike", "winspike")}


def listing(repo):
    """{kind: [file names]} of a libretro-thumbnails folder, through git (the newest commit's tree, no pictures)"""
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run(["git", "clone", "--quiet", "--depth", "1", "--filter=blob:none", "--no-checkout",
                        f"https://github.com/libretro-thumbnails/{repo}.git", tmp], check=True)
        return {kind: [n for n in subprocess.run(["git", "-C", tmp, "ls-tree", "-z", "--name-only", f"HEAD:{kind}"],
                                                 capture_output=True, text=True, check=True).stdout.split("\0")
                       if n.endswith(".png")] for kind in KINDS}


def full_names():
    """{set: its name in full} of MAME's Konami games"""
    row = re.compile(r'^GAMEL?\(\s*\d+,\s*(\w+)\s*,[^"]*"[^"]*",\s*"((?:[^"\\]|\\.)*)"', re.M)
    out = {}
    for f in sorted((MAME / "src/mame/konami").glob("*.cpp")):
        out.update(row.findall(f.read_text(encoding="utf-8")))
    return out


def games():
    """[(set, parent or itself)] in the app's order"""
    text = (ROOT / "src/core/konami_games.c").read_text(encoding="utf-8")
    return [(s, p or s) for s, p in re.findall(r'^    \{"(\w+)", "(\w*)", "', text, re.M)]


def norm(s):
    return re.sub(r"[^a-z0-9]", "", s.lower())


def split(name):
    """'GTI Club (ver UAA)' -> 'gticlub', {'uaa'}"""
    base, _, rest = name.partition(" (")
    return norm(base), {norm(w) for w in re.findall(r"[^(),\s]+", rest)} - {"ver", "version", ""}


def best(index, name):
    """the file of the same name, sharing most of its brackets' words (then the one with the fewest others)"""
    base, words = split(name)
    picks = [(-len(words & extra), len(extra), f) for f, extra in index.get(base, [])]
    return min(picks) if picks else None


def main():
    names, sets = full_names(), games()
    lists = [listing(r) for r in REPOS]
    index = {}
    for r, kinds in enumerate(lists):
        for k, files in kinds.items():
            index[r, k] = {}
            for f in files:
                base, extra = split(f[:-4])
                index[r, k].setdefault(base, []).append((f, extra))
    rows, missing = [], []
    for name, family in sets:
        relatives = [s for s, p in sets if p == family and s != name]
        picks = []
        for k in KINDS:
            found = (0, "")
            # its own name in each folder, then its other versions'
            for s in [name, family, *relatives]:
                hit = next(((r, b[2]) for r in range(len(REPOS)) if (b := best(index[r, k], names[s]))), None)
                if hit:
                    found = hit
                    break
            else:
                hits = (ARCADEDB.get(s, ("", ""))[k == "Named_Snaps"] for s in [name, family, *relatives])
                hit = next(filter(None, hits), None)
                if hit:
                    picks.append((2, hit))
                    continue
                missing.append(f"{name}: {names[name]}: {k}")
            picks.append(found)
        if any(f for _, f in picks):
            rows.append((name, picks))

    def q(s):
        return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'

    out = ROOT / "src/core/konami_art.inc"
    out.write_text("/* KonamiStation's pictures from libretro-thumbnails, made by tools/make-konami-art.py: set, title screen (its\n"
                   " * folder in KONAMI_ART_REPOS, its file in Named_Titles; 2: ArcadeDB's of that set), in-game picture (the same,\n"
                   " * in Named_Snaps). */\n" +
                   "".join(f"    {{{q(s)}, {t[0]}, {q(t[1])}, {p[0]}, {q(p[1])}}},\n" for s, (t, p) in rows),
                   encoding="utf-8", newline="\n")
    print(f"{len(rows)} of {len(sets)} sets with pictures -> {out}")
    for m in missing:
        print("none:", m)


if __name__ == "__main__":
    main()
