#!/usr/bin/env python3
"""TriforceStation's theme backgrounds, drawn here from nothing (no game's or company's art), 1920x1080:

  systems/triforce/assets/themes/{emblem,overdrive,candy,ballpark,carpet,pixels}.jpg

The posters stand across the middle and the names and hints are at the bottom, and Settings' tabs are near the top (140 to 210), so each picture is quiet there.

  python3 tools/make-triforce-themes.py [name...]

SPDX-License-Identifier: GPL-3.0-or-later
"""
import math
import random
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parent.parent / "systems" / "triforce" / "assets" / "themes"
W, H = 1920, 1080
K = 2  # drawn at twice the size


def ramp(stops):
    """A vertical gradient from (position 0..1, (r, g, b)) stops"""
    t = np.linspace(0, 1, H)
    p = [s[0] for s in stops]
    rows = np.stack([np.interp(t, p, [s[1][c] for s in stops]) for c in range(3)], axis=1)
    return np.repeat(rows[:, None, :], W, axis=1).astype(np.float32)


def glow(cx, cy, rx, ry, colour, power=1.0):
    y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    g = np.exp(-(((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2)) * power
    return g[..., None] * np.array(colour, np.float32)


def picture(a, seed=1, grain=1.6):
    """An array as a picture, with a little noise so its gradients don't band"""
    n = np.random.default_rng(seed).normal(0, grain, (H, W, 1)).astype(np.float32)
    return Image.fromarray(np.clip(a + n, 0, 255).astype(np.uint8), "RGB")


def layer():
    img = Image.new("RGBA", (W * K, H * K), (0, 0, 0, 0))
    return img, ImageDraw.Draw(img)


def down(img):
    return img.resize((W, H), Image.LANCZOS)


def light(base, img, blur=0.0, gain=1.0):
    """img's light added to base, blurred first"""
    flat = Image.new("RGB", img.size, (0, 0, 0))
    flat.paste(img, (0, 0), img)
    if blur:
        flat = flat.filter(ImageFilter.GaussianBlur(blur))
    if gain != 1.0:
        flat = flat.point(lambda v: min(255, int(v * gain)))
    return ImageChops.add(base, flat)


def pts(*p):
    return [(x * K, y * K) for x, y in p]


def emblem():
    a = ramp([(0, (5, 8, 26)), (0.45, (11, 20, 62)), (1, (3, 5, 16))])
    a += glow(960, 470, 760, 420, (38, 44, 92)) + glow(960, 330, 300, 230, (70, 48, 8))
    base = picture(a)
    img, d = layer()
    gold = (232, 178, 58)
    top, half, tall = 62, 266, 460  # the three triangles: one on two
    for x, y in ((960, top), (960 - half, top + tall), (960 + half, top + tall)):
        shape = pts((x, y), (x + half, y + tall), (x - half, y + tall))
        d.polygon(shape, fill=gold + (13,))
        for w, alpha in ((5, 105), (1, 160)):
            d.line(shape + shape[:2], fill=gold + (alpha,), width=w * K, joint="curve")
        d.line(pts((x, y), (x, y + tall * 0.62)), fill=gold + (40,), width=K)
        d.line(pts((x - half, y + tall), (x, y + tall * 0.62), (x + half, y + tall)), fill=gold + (40,), width=K)
    ring, r = layer()
    for w, c in ((10, (150, 165, 205, 70)), (3, (240, 205, 110, 150))):
        r.ellipse((130 * K, 380 * K, 1790 * K, 760 * K), outline=c, width=w * K)
    ring = ring.rotate(17, resample=Image.BICUBIC, center=(960 * K, 570 * K))
    small, wide = down(img), down(ring)
    for s, g in ((small, 0.8), (wide, 0.8)):
        base = light(base, s, 0, 0.75)
        base = light(base, s, 16, g)
    dust, d = layer()
    rnd = random.Random(7)
    for _ in range(170):
        x, y, s = rnd.random() * W, rnd.random() ** 0.8 * H, rnd.choice((1, 1, 1.6, 2.4))
        d.ellipse(pts((x - s, y - s), (x + s, y + s)), fill=(255, 220, 140, rnd.randint(30, 150)))
    return light(base, down(dust))


def overdrive():
    a = ramp([(0, (8, 5, 26)), (0.42, (28, 12, 62)), (0.5, (52, 20, 84)), (0.62, (16, 8, 40)), (1, (4, 3, 14))])
    a += glow(960, 480, 420, 70, (120, 70, 190)) + glow(960, 480, 120, 34, (150, 190, 255))
    base = picture(a)
    rnd = random.Random(21)
    colours = ((40, 205, 255), (255, 110, 40), (190, 80, 255), (255, 60, 140), (235, 240, 255))
    for blur, count, gain in ((9, 70, 0.8), (1.2, 120, 0.75)):
        img, d = layer()
        for _ in range(count):
            t = rnd.uniform(0, 2 * math.pi)
            if abs(math.sin(t)) < 0.16:
                continue
            r0 = rnd.uniform(140, 900)
            r1 = r0 * rnd.uniform(1.25, 1.9) + 40
            c = rnd.choice(colours)
            for i in range(14):  # each streak brighter and wider towards us
                s0, s1 = r0 + (r1 - r0) * i / 14, r0 + (r1 - r0) * (i + 1.2) / 14
                p = [(960 + math.cos(t) * s * 1.35, 480 + math.sin(t) * s * 0.85) for s in (s0, s1)]
                d.line(pts(*p), fill=c + (int(8 + 105 * (i / 13) ** 1.5),), width=max(1, int(K * (0.6 + r1 / 420))))
        base = light(base, down(img), blur, gain)
    # the track: its two edges and the plates between them, running to the horizon
    img, d = layer()
    for side in (-1, 1):
        for off, w, c in ((0, 7, (40, 205, 255, 190)), (46, 3, (255, 110, 40, 170))):
            d.line(pts((960 + side * 22, 486), (960 + side * (1060 + off * 4), 1080)), fill=c, width=w * K)
    for i in range(1, 15):
        z = (i / 14) ** 2.6
        y, half = 486 + 594 * z, 22 + 1038 * z
        d.line(pts((960 - half, y), (960 + half, y)), fill=(120, 90, 220, int(18 + 60 * z)), width=max(1, int(3 * z * K)))
    edge = down(img)
    base = light(light(base, edge, 0, 0.7), edge, 14, 0.9)
    shade = np.asarray(base).astype(np.float32)
    shade *= 1 - 0.45 * np.clip((np.arange(H) - 800) / 280, 0, 1)[:, None, None]
    return picture(shade, 3, 0.8)


def candy():
    base = picture(ramp([(0, (118, 205, 250)), (0.55, (200, 238, 253)), (0.75, (255, 246, 222)), (1, (255, 246, 222))]), 2, 0.6)
    a = np.asarray(base).astype(np.float32)
    y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    rays = (np.sin(np.arctan2(y - 700, x - 960) * 28) > 0).astype(np.float32) * np.clip(1 - y / 720, 0, 1)
    base = picture(a + rays[..., None] * 11, 2, 0.5)
    img, d = layer()

    def puff(cx, cy, s, alpha):
        for dx, dy, r in ((-92, 14, 44), (-42, -16, 60), (22, -30, 72), (82, 0, 54), (128, 20, 36)):
            d.ellipse(pts((cx + (dx - r) * s, cy + (dy - r) * s), (cx + (dx + r) * s, cy + (dy + r) * s)), fill=(255, 255, 255, alpha))
        d.rounded_rectangle(pts((cx - 134 * s, cy + 6 * s), (cx + 164 * s, cy + 58 * s)), int(26 * s * K), fill=(255, 255, 255, alpha))

    for c in ((230, 220, 1.0), (1640, 190, 1.15), (880, 130, 0.62), (1270, 330, 0.5), (520, 390, 0.55), (60, 520, 0.7), (1830, 480, 0.75)):
        puff(*c, 235)

    def hill(cx, top, r, fill, stripe):
        d.ellipse(pts((cx - r, top), (cx + r, top + 2 * r * 0.62)), fill=fill)
        for i in range(-3, 4):  # candy stripes over it
            x0 = cx + i * r * 0.3
            d.line([(int((x0 + math.sin(t * 2.4) * 26) * K), int((top + 26 + (i * i) * r * 0.026 + t * 420) * K)) for t in np.linspace(0, 1, 24)],
                   fill=stripe, width=int(9 * K), joint="curve")

    hill(300, 690, 520, (142, 222, 150, 255), (166, 233, 170, 255))
    hill(1640, 660, 560, (150, 226, 190, 255), (174, 237, 206, 255))
    hill(960, 760, 760, (176, 236, 150, 255), (196, 243, 172, 255))
    # a ribbon of track with its chequered edge and red and white kerb along the bottom
    top = [(x, 968 + 16 * math.sin(x / 230)) for x in range(0, W + 9, 8)]
    d.polygon(pts(*top, (W, H), (0, H)), fill=(255, 250, 240, 255))
    for i, (x0, y0) in enumerate(top[:-1:5]):
        y1 = 968 + 16 * math.sin((x0 + 40) / 230)
        d.polygon(pts((x0, y0 - 16), (x0 + 40, y1 - 16), (x0 + 40, y1), (x0, y0)), fill=(255, 96, 120, 255) if i % 2 else (255, 255, 255, 255))
    rnd = random.Random(5)
    for _ in range(46):  # confetti, up in the sky
        cx, cy, s, t = rnd.random() * W, rnd.random() * 330, rnd.uniform(5, 10), rnd.uniform(0, 3.1)
        c = rnd.choice(((255, 110, 150), (255, 205, 60), (90, 200, 170), (150, 130, 240)))
        d.polygon(pts(*[(cx + math.cos(t + k * math.pi / 2) * s * (1.5 if k % 2 else 0.8), cy + math.sin(t + k * math.pi / 2) * s) for k in range(4)]), fill=c + (190,))
    base = base.convert("RGBA")
    base.alpha_composite(down(img))
    return base.convert("RGB")


def ballpark():
    a = ramp([(0, (40, 22, 74)), (0.25, (120, 44, 88)), (0.45, (214, 92, 66)), (0.57, (250, 156, 78)), (0.6, (120, 60, 50)), (1, (20, 14, 14))])
    a += glow(960, 610, 420, 170, (90, 70, 20))
    base = picture(a, 4)
    img, d = layer()
    d.ellipse(pts((860, 500), (1060, 700)), fill=(255, 240, 190, 255))
    rnd = random.Random(9)
    for _ in range(26):  # long evening clouds
        x, y, w = rnd.random() * W, rnd.uniform(120, 470), rnd.uniform(160, 520)
        d.ellipse(pts((x - w, y - w * 0.022), (x + w, y + w * 0.022)), fill=(255, 170, 120, rnd.randint(22, 60)))
    base = base.convert("RGBA")
    base.alpha_composite(down(img).filter(ImageFilter.GaussianBlur(2)))
    img, d = layer()
    dark = (30, 17, 34, 255)
    rim = lambda x: 560 + 70 * (1 - ((x - 960) / 960) ** 2)  # the stands: higher at the sides
    d.polygon(pts(*[(x, rim(x)) for x in range(0, W + 1, 16)], (W, 760), (0, 760)), fill=dark)
    for _ in range(1500):  # the crowd
        x = rnd.random() * W
        y = rnd.uniform(rim(x) + 8, 735)
        d.ellipse(pts((x - 2.2, y - 2.2), (x + 2.2, y + 2.2)), fill=rnd.choice(((96, 54, 66), (120, 70, 62), (74, 48, 78), (150, 96, 70))) + (150,))
    lamps = []
    for x, top in ((150, 352), (470, 430), (1450, 430), (1770, 352)):
        d.line(pts((x, top + 40), (x, 640)), fill=dark, width=12 * K)
        d.rounded_rectangle(pts((x - 92, top - 44), (x + 92, top + 48)), 8 * K, fill=dark)
        lamps += [(x + i * 34, top - 22 + j * 24) for i in range(-2, 3) for j in range(3)]
    # the infield: earth, its chalk lines to home plate, a stripe of cut grass
    d.polygon(pts((0, 735), (W, 735), (W, H), (0, H)), fill=(34, 52, 32, 255))
    for i in range(0, 14, 2):
        d.polygon(pts((960 + (i - 7) * 90, 735), (960 + (i - 6) * 90, 735), (960 + (i - 6) * 420, H), (960 + (i - 7) * 420, H)), fill=(40, 62, 38, 255))
    d.polygon(pts((960, 768), (1560, 905), (1160, H), (760, H), (360, 905)), fill=(92, 50, 34, 255))
    d.polygon(pts((960, 802), (1330, 900), (960, 1032), (590, 900)), fill=(40, 60, 37, 255))
    d.line(pts((250, 868), (960, 1100), (1670, 868)), fill=(225, 210, 190, 110), width=5 * K)
    base.alpha_composite(down(img))
    img, d = layer()
    for x, y in lamps:
        d.ellipse(pts((x - 9, y - 9), (x + 9, y + 9)), fill=(255, 240, 205, 255))
    l = down(img)
    base = light(light(light(base.convert("RGB"), l), l, 12, 1.6), l, 60, 2.2)
    a = np.asarray(base).astype(np.float32)
    t = np.arange(H) / H
    a *= (0.80 - 0.42 * np.clip((t - 0.68) / 0.32, 0, 1))[:, None, None]
    a *= (0.72 + 0.28 * np.clip(np.minimum(np.arange(W), W - np.arange(W)) / 420, 0, 1))[None, :, None]  # its sides darker
    return picture(a, 5, 0.8)


def carpet():
    """The floor of every arcade of 1994"""
    base = picture(ramp([(0, (11, 8, 26)), (1, (9, 6, 22))]), 6, 1.2)
    rnd = random.Random(1994)
    neon = ((255, 60, 150), (40, 220, 255), (255, 215, 50), (120, 255, 110), (170, 90, 255), (255, 130, 40))
    img, d = layer()
    spots = []
    while len(spots) < 92:  # spread out: none on another
        x, y = rnd.uniform(-20, W + 20), rnd.uniform(-20, H + 20)
        if all((x - a) ** 2 + (y - b) ** 2 > 128 ** 2 for a, b in spots):
            spots.append((x, y))
        elif rnd.random() < 0.0004:
            break
    for n, (x, y) in enumerate(spots):
        c, c2 = rnd.sample(neon, 2)
        t, kind, s = rnd.uniform(0, 2 * math.pi), n % 6, rnd.uniform(0.85, 1.25)
        turn = lambda u, v: (x + (u * math.cos(t) - v * math.sin(t)) * s, y + (u * math.sin(t) + v * math.cos(t)) * s)
        if kind == 0:  # a squiggle
            p = [turn(i * 3 - 54, 15 * math.sin(i / 2.9)) for i in range(37)]
            d.line(pts(*p), fill=c + (255,), width=int(8 * K), joint="curve")
        elif kind == 1:  # three triangles, of course
            for u, v in ((0, -30), (-19, 3), (19, 3)):
                d.polygon(pts(turn(u, v), turn(u + 18, v + 31), turn(u - 18, v + 31)), fill=c + (255,))
        elif kind == 2:  # a ringed planet
            d.ellipse(pts((x - 23 * s, y - 23 * s), (x + 23 * s, y + 23 * s)), fill=c + (255,))
            d.line(pts(*[turn(44 * math.cos(q / 12 * math.pi), 11 * math.sin(q / 12 * math.pi)) for q in range(-2, 15)]), fill=c2 + (255,), width=int(5 * K), joint="curve")
        elif kind == 3:  # a zigzag
            d.line(pts(*[turn(i * 17 - 51, 15 if i % 2 else -15) for i in range(7)]), fill=c + (255,), width=int(8 * K), joint="curve")
        elif kind == 4:  # a star
            d.polygon(pts(*[turn(math.cos(q * math.pi / 5) * (32 if q % 2 else 14), math.sin(q * math.pi / 5) * (32 if q % 2 else 14)) for q in range(10)]), fill=c + (255,))
        else:  # a ball and its stripe
            d.ellipse(pts((x - 20 * s, y - 20 * s), (x + 20 * s, y + 20 * s)), outline=c + (255,), width=int(7 * K))
            d.ellipse(pts((x - 6 * s, y - 6 * s), (x + 6 * s, y + 6 * s)), fill=c2 + (255,))
    for _ in range(520):  # the flecks between
        x, y, r = rnd.random() * W, rnd.random() * H, rnd.uniform(1, 2.6)
        d.ellipse(pts((x - r, y - r), (x + r, y + r)), fill=rnd.choice(neon) + (200,))
    s = down(img)
    base = light(light(base, s, 0, 0.62), s, 13, 0.5)
    # worn in the middle and at the bottom, where the posters and the names are
    a = np.asarray(base).astype(np.float32)
    y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    worn = np.exp(-(((x - 960) / 1150) ** 4 + ((y - 500) / 330) ** 4)) * 0.5 + np.clip((y - 740) / 130, 0, 1) * 0.62
    worn += np.exp(-(((y - 175) / 50) ** 4)) * 0.35
    worn += np.clip(1 - x / 1000, 0, 1) ** 0.4 * np.clip(1 - y / 130, 0, 1) ** 0.4 * 0.6  # (the app's name, the tabs)
    pile = 1 - 0.10 * ((x.astype(int) + y.astype(int)) % 3 == 0)
    return picture(a * ((1 - np.clip(worn, 0, 0.7)) * pile)[..., None], 8, 2.2)


def pixels():
    """A machine waiting for a coin: 320x180, in pixels as large as a thumb"""
    w, h = 320, 180
    img = Image.new("RGB", (w, h))
    d = ImageDraw.Draw(img)
    bands = ((0, (12, 10, 36)), (34, (20, 15, 54)), (62, (34, 22, 78)), (84, (58, 30, 98)), (100, (92, 40, 108)), (112, (138, 54, 106)))
    for i, (y, c) in enumerate(bands):
        d.rectangle((0, y, w, h), fill=c)
        if i:  # each band dithered into the one above
            for x in range(0, w, 2):
                d.point((x, y - 2), c)
                d.point((x + 1, y - 1), c)
                d.point((x, y - 1), c)
    rnd = random.Random(80)
    for _ in range(95):
        x, y = rnd.randrange(w), rnd.randrange(78)
        c = rnd.choice(((255, 255, 255), (150, 160, 230), (255, 220, 130)))
        d.point((x, y), c)
        if rnd.random() < 0.13:
            d.line((x - 1, y, x + 1, y), fill=c)
            d.line((x, y - 1, x, y + 1), fill=c)
    d.ellipse((272, 42, 306, 76), fill=(255, 232, 160))  # the moon
    for x, y, r in ((282, 53, 3), (294, 62, 4), (290, 48, 2)):
        d.ellipse((x - r, y - r, x + r, y + r), fill=(232, 200, 126))
    y = 0
    for base, step, c, seed in ((112, 5, (48, 26, 84), 3), (124, 4, (30, 18, 62), 11)):  # two ranges of blocky hills
        r, y = random.Random(seed), base
        for x in range(0, w, 6):
            y = min(base + 9, max(base - 16, y + r.choice((-step, 0, 0, step))))
            d.rectangle((x, y, x + 5, h), fill=c)
    d.rectangle((0, 142, w, h), fill=(16, 11, 38))
    for x in range(0, w + 16, 16):  # the ground: bricks
        for row in range(3):
            o = 8 if row % 2 else 0
            d.rectangle((x + o - 8, 144 + row * 12, x + o + 6, 154 + row * 12), fill=(26, 18, 56))
            d.line((x + o - 8, 144 + row * 12, x + o + 6, 144 + row * 12), fill=(38, 26, 76))

    def coin(cx, cy, half):
        for dy in range(-6, 7):
            hw = round(half * math.sqrt(max(0, 1 - (dy / 6.6) ** 2)))
            d.line((cx - hw, cy + dy, cx + hw, cy + dy), fill=(250, 196, 50))
            d.point((cx - hw, cy + dy), (176, 104, 22))
            d.point((cx + hw, cy + dy), (176, 104, 22))
        if half > 2:
            d.line((cx, cy - 3, cx, cy + 3), fill=(176, 104, 22))
            d.point((cx - 2, cy - 3), (255, 248, 200))

    for i, half in enumerate((5, 4, 2, 1, 2, 4, 5)):  # a coin turning over, along an arc
        coin(162 + i * 12, round(15 - 6 * math.sin(i / 6 * math.pi)), half)

    def saucer(cx, cy, c):
        for r, row in enumerate((".....ooo.....", "....ooooo....", "...ooooooo...", "..#########..", "#############", ".##*##*##*##.", "...#######...")):
            for q, ch in enumerate(row):
                if ch != ".":
                    d.point((cx - 6 + q, cy + r), {"#": c, "o": (190, 240, 255), "*": (255, 240, 150)}[ch])

    saucer(30, 60, (120, 240, 170))
    saucer(54, 70, (120, 240, 170))
    saucer(262, 84, (255, 110, 160))
    big = img.resize((W, H), Image.NEAREST)
    a = np.asarray(big).astype(np.float32)
    a[::3] *= 0.86  # a tube's lines
    return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), "RGB")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    for name in sys.argv[1:] or ("emblem", "overdrive", "candy", "ballpark", "carpet", "pixels"):
        globals()[name]().save(OUT / f"{name}.jpg", quality=90, subsampling=0)
        print("wrote", OUT / f"{name}.jpg")
