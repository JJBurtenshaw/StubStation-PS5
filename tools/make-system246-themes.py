#!/usr/bin/env python3
"""SystemStation's shelf pictures, drawn here (no photographs, no one's art): systems/system246/assets/

  shelf_bg.jpg       System 246, the default theme: beams of red and blue light, as between its artwork's four scenes
  theme_arena.jpg    Arena        theme_coast.jpg    Coast Road
  theme_ruins.jpg    Ruins        theme_harbour.jpg  Harbour

Dark and soft on purpose: the title screens, the games' names and the pills are drawn over them.

  python3 tools/make-system246-themes.py

SPDX-License-Identifier: GPL-3.0-or-later
"""
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parent.parent / "systems" / "system246" / "assets"
W, H = 1920, 1080
Y, X = np.mgrid[0:H, 0:W].astype(np.float32)


def rgb(text):
    return np.array([int(text[i:i + 2], 16) for i in (0, 2, 4)], np.float32) / 255


def gradient(stops):
    """top to bottom: [(height 0..1, colour)]"""
    at = [s[0] * (H - 1) for s in stops]
    cols = np.array([rgb(s[1]) for s in stops])
    return np.stack([np.interp(Y, at, cols[:, c]) for c in range(3)], -1).astype(np.float32)


def glow(cx, cy, rx, ry, colour, strength):
    d = ((X - cx) / rx) ** 2 + ((Y - cy) / ry) ** 2
    return np.exp(-d)[..., None] * rgb(colour) * strength


def mask(draw, blur=0.0):
    """what draw(ImageDraw, scale) draws, smooth-edged, 0..1"""
    im = Image.new("L", (W * 2, H * 2))
    draw(ImageDraw.Draw(im), 2)
    im = im.resize((W, H), Image.LANCZOS)
    if blur:
        im = im.filter(ImageFilter.GaussianBlur(blur))
    return (np.asarray(im, np.float32) / 255)[..., None]


def over(img, m, colour):
    return img * (1 - m) + rgb(colour) * m


def beam(x0, y0, angle, spread, length, colour, strength):
    """a spotlight's cone from (x0, y0); angle in degrees from straight down"""
    a = np.radians(angle)
    dx, dy = X - x0, Y - y0
    along = dx * np.sin(a) + dy * np.cos(a)
    across = dx * np.cos(a) - dy * np.sin(a)
    width = 10 + np.maximum(along, 0) * np.tan(np.radians(spread))
    v = np.exp(-(across / width) ** 2) * np.exp(-np.maximum(along, 0) / length) * (along > 0)
    return v[..., None] * rgb(colour) * strength


def reflect(img, horizon, strength, blur):
    """the picture above the horizon mirrored below it, smeared downwards"""
    out = img.copy()
    n = H - horizon
    src = np.clip(horizon - 1 - (np.arange(n) * 0.8).astype(int), 0, H - 1)
    m = Image.fromarray((np.clip(img[src], 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(blur))
    m = np.asarray(m, np.float32) / 255
    fade = np.linspace(1, 0.25, n)[:, None, None]
    out[horizon:] += m * strength * fade
    return out


def lamps(img, points, colour, size, strength):
    for x, y in points:
        r = int(size * 5)
        x, y = int(x), int(y)
        ys, xs = slice(max(0, y - r), y + r), slice(max(0, x - r), x + r)
        d = ((X[ys, xs] - x) ** 2 + (Y[ys, xs] - y) ** 2) / size ** 2
        img[ys, xs] += (np.exp(-d) + 0.25 * np.exp(-d / 8))[..., None] * rgb(colour) * strength


def save(name, img, rng, vignette=0.45):
    d = ((X - W / 2) / (W * 0.62)) ** 2 + ((Y - H / 2) / (H * 0.68)) ** 2
    img = img * (1 - vignette * np.clip(d, 0, 1))[..., None]
    img = img + rng.normal(0, 0.0035, (H, W, 1)) + rng.uniform(-0.5, 0.5, img.shape) / 255  # no bands in the dark
    Image.fromarray((np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8)).save(OUT / name, quality=92, subsampling=0)
    print("wrote", OUT / name)


def system246(rng):
    img = gradient([(0, "0a0506"), (0.55, "100709"), (1, "060304")])
    lean = 0.42  # the artwork's: its lines lean right as they rise
    for x0, w, colour, s in ((250, 5, "ff2a1c", 0.75), (420, 60, "7a120c", 0.5), (735, 3, "2a50ff", 0.4),
                             (1240, 3, "ff2a1c", 0.38), (1500, 70, "10207a", 0.5), (1690, 5, "2f5cff", 0.75)):
        d = (X + (Y - H / 2) * lean - x0) / np.sqrt(1 + lean ** 2)
        run = 0.35 + 0.65 * np.exp(-((Y - H * (0.35 if x0 < W / 2 else 0.65)) / (H * 0.42)) ** 2)
        line = np.exp(-(d / w) ** 2) * 0.55 + np.exp(-np.abs(d) / 70) * 0.30 + np.exp(-np.abs(d) / 260) * 0.12
        img += (line * run)[..., None] * rgb(colour) * s
    save("shelf_bg.jpg", img, rng)


def arena(rng):
    horizon = 760
    img = gradient([(0, "0a0618"), (0.45, "170b30"), (0.70, "241043"), (0.71, "0c0718"), (1, "05030c")])
    # the crowd, out of focus
    for _ in range(900):
        x, y = rng.uniform(0, W), horizon - 20 - abs(rng.normal(0, 60))
        lamps(img, [(x, y)], ["b48cff", "ff8ae0", "7aa8ff"][rng.integers(3)], rng.uniform(1.2, 3), rng.uniform(0.03, 0.16))
    # screens either side
    for x0, x1 in ((60, 470), (1450, 1860)):
        s = mask(lambda d, k: d.rounded_rectangle([x0 * k, 430 * k, x1 * k, 600 * k], 8 * k, fill=255), 6)
        img += s * (0.5 + 0.5 * np.sin(X / 47 + Y / 31 + x0))[..., None] * rgb("8a3cff") * 0.20 + s * rgb("3a6cff") * 0.10
    # the truss and its lights
    truss = mask(lambda d, k: [d.arc([-300 * k, (-430 + o) * k, 2220 * k, (250 + o) * k], 20, 160, fill=255, width=5 * k)
                               for o in (0, 34)])
    img = over(img, truss * 0.8, "05030a")
    for i, x in enumerate(np.linspace(140, 1780, 9)):
        y = -90 + 340 * np.sqrt(max(0, 1 - ((x - 960) / 1260) ** 2)) + 22
        c = ["ff4fd0", "7a5cff", "4f8cff"][i % 3]
        img += beam(x, y, (960 - x) / 960 * 34 + (8 if i % 2 else -8), 3.6, 620, c, 0.34)
        lamps(img, [(x, y)], c, 9, 0.8)
    above = img.copy()
    above[horizon:] = 0
    img = reflect(np.where((Y < horizon)[..., None], img, img), horizon, 0.55, 14)
    img += glow(960, horizon + 40, 700, 90, "c040e0", 0.16)
    save("theme_arena.jpg", img, rng)


def skyline(rng, base, tallest, middle, spread):
    boxes, x = [], -20
    while x < W + 20:
        w = rng.uniform(26, 74)
        h = 24 + tallest * np.exp(-((x - middle) / spread) ** 2) * rng.uniform(0.35, 1) + rng.uniform(0, 26)
        boxes.append((x, base - h, x + w, base + 4))
        x += w * rng.uniform(0.75, 1.15)
    return boxes


def coast(rng):
    horizon = 640
    img = gradient([(0, "071024"), (0.30, "10254a"), (0.50, "4a3a58"), (0.592, "d8743c"), (0.594, "0b1c36"), (1, "040a16")])
    img *= 0.72
    img += glow(520, horizon, 620, 150, "ff8a3c", 0.42) * (Y < horizon)[..., None]
    for _ in range(46):  # long thin clouds
        cy = rng.uniform(150, 560)
        img += glow(rng.uniform(0, W), cy, rng.uniform(180, 420), rng.uniform(5, 15), "ff9a62", rng.uniform(0.02, 0.07) * (cy / 560))
    hills = [(0, horizon)] + [(x, horizon - 90 - 110 * np.sin(x / 330 + 0.6) - 26 * np.sin(x / 97)) for x in range(0, W + 1, 20)] + [(W, horizon)]
    img = over(img, mask(lambda d, k: d.polygon([(x * k, y * k) for x, y in hills], fill=255), 1.5), "121a33")
    back, front = skyline(rng, horizon, 400, 1640, 330), skyline(rng, horizon, 190, 1760, 520)
    for boxes, colour, lit in ((back, "0f1a33", 0.25), (front, "091125", 0.4)):
        img = over(img, mask(lambda d, k: [d.rectangle([c * k for c in b], fill=255) for b in boxes]), colour)
        pts = [(x, y) for b in boxes for x in np.arange(b[0] + 7, b[2] - 5, 9) for y in np.arange(b[1] + 8, b[3] - 8, 11)
               if rng.random() < lit * 0.5]
        lamps(img, pts, "ffc27a", 1.7, 0.5)
    img = reflect(img, horizon, 0.55, 9)
    for _ in range(420):  # glints on the water
        y = horizon + 4 + abs(rng.normal(0, 150))
        if y < H - 4:
            img += 0
            x, w = rng.normal(620, 340), rng.uniform(12, 60) * (1 + (y - horizon) / 200)
            x0, x1 = int(max(0, x - w)), int(min(W, x + w))
            if x1 > x0:
                img[int(y):int(y) + 2, x0:x1] += rgb("ff9a52") * rng.uniform(0.02, 0.09)
    # the road along the shore, its guard rail and two cars' tail lights streaking away
    road = [(0, 1010), (700, 985), (1300, 930), (1920, 820), (1920, 1080), (0, 1080)]
    img = over(img, mask(lambda d, k: d.polygon([(x * k, y * k) for x, y in road], fill=255), 2), "05080f")
    curve = lambda x, off: float(np.interp(x, [0, 700, 1300, 1920], [1010, 985, 930, 820])) + off
    xs = np.linspace(0, W, 241)
    smooth = np.convolve(np.pad([curve(x, 0) for x in xs], 30, mode="edge"), np.ones(61) / 61, "valid")
    for off, colour, width, blur, s in ((34, "ff3a28", 3, 2, 0.55), (34, "ff3a28", 5, 14, 0.5), (62, "ffd9a8", 3, 2, 0.38), (62, "ffd9a8", 5, 14, 0.3)):
        img += mask(lambda d, k: d.line([(x * k, (y + off) * k) for x, y in zip(xs, smooth)], fill=255, width=width * k), blur) * rgb(colour) * s * (0.25 + 0.75 * X / W)[..., None]
    save("theme_coast.jpg", img, rng)


def ruins(rng):
    ground = 800
    img = gradient([(0, "1a0a0c"), (0.35, "45170f"), (0.62, "a8501c"), (0.74, "d08a34"), (0.75, "1a0c08"), (1, "080403")])
    img *= 0.62
    img += glow(1180, 690, 520, 230, "ffb040", 0.30) * (Y < ground)[..., None]
    for _ in range(70):
        cy = rng.uniform(40, 560)
        img += glow(rng.uniform(0, W), cy, rng.uniform(160, 460), rng.uniform(10, 34), "e0602a" if rng.random() < 0.6 else "240a0a",
                    rng.uniform(0.02, 0.07))
        img *= 1 - 0.10 * np.exp(-((X - rng.uniform(0, W)) / 380) ** 2 - ((Y - cy) / 24) ** 2)[..., None]

    def arcade(d, k, x0, n, step, top, base, pier, broken):
        d.rectangle([x0 * k, top * k, (x0 + n * step + pier) * k, base * k], fill=255)
        for i in range(n):
            a = x0 + i * step + pier
            w = step - pier
            r = w / 2
            spring = top + 34 + r
            d.pieslice([a * k, (spring - r) * k, (a + w) * k, (spring + r) * k], 180, 360, fill=0)
            d.rectangle([a * k, spring * k, (a + w) * k, base * k], fill=0)
        for x, w, h in broken:  # the wall's worn top
            d.polygon([(x * k, (top - 2) * k), ((x + w) * k, (top - 2) * k), ((x + w * 0.7) * k, (top + h) * k), ((x + w * 0.2) * k, (top + h * 0.7) * k)], fill=0)

    far = mask(lambda d, k: arcade(d, k, 330, 9, 150, 560, ground, 34, [(520, 110, 22), (1130, 160, 26)]), 1.2)
    img = over(img, far * (Y < ground)[..., None], "3c1a12")
    near = mask(lambda d, k: (arcade(d, k, -150, 2, 330, 330, ground + 30, 90, [(120, 190, 40), (420, 120, 60)]),))
    img = over(img, near, "150907")
    near = mask(lambda d, k: (arcade(d, k, 1420, 2, 330, 270, ground + 30, 90, [(1420, 90, 70), (1660, 200, 36)]),))
    img = over(img, near, "150907")
    # banners
    for x in (560 - 35, 1465 - 26):
        img = over(img, mask(lambda d, k: d.polygon([(x * k, 400 * k), ((x + 52) * k, 400 * k), ((x + 52) * k, 640 * k), ((x + 26) * k, 670 * k), (x * k, 640 * k)], fill=255), 1), "5a1012")
    # paving, lit from behind
    for i in range(1, 11):
        y = ground + 28 * i ** 1.25 * 0.62
        if y < H:
            img[int(y):int(y) + 2] += rgb("c0682c") * 0.10 * (1 - (y - ground) / (H - ground))
    img += glow(1100, ground + 30, 760, 70, "ff9a3c", 0.20) * (Y >= ground)[..., None]
    for _ in range(90):  # embers
        lamps(img, [(rng.uniform(0, W), rng.uniform(250, 1000))], "ff9a3c", rng.uniform(1, 2.2), rng.uniform(0.12, 0.5))
    save("theme_ruins.jpg", img, rng)


def harbour(rng):
    horizon = 790
    img = gradient([(0, "050b12"), (0.45, "0c2230"), (0.70, "2a3c48"), (0.731, "6a4a34"), (0.732, "08161f"), (1, "03080c")])
    img *= 0.8
    img += glow(1500, horizon, 460, 130, "ff8a3a", 0.26) * (Y < horizon)[..., None]
    img += beam(1650, 170, -38, 5.0, 720, "bfe6ff", 0.34)  # the searchlight

    def helicopter(d, k):
        q = lambda *p: [(x * k, y * k) for x, y in p]
        d.ellipse(q((1618, 138), (1690, 176)), fill=255)
        d.polygon(q((1676, 146), (1782, 140), (1782, 149), (1680, 166)), fill=255)
        d.polygon(q((1776, 142), (1792, 116), (1798, 116), (1788, 149)), fill=255)
        d.line(q((1560, 124), (1750, 130)), fill=255, width=3 * k)
        d.line(q((1655, 126), (1655, 140)), fill=255, width=5 * k)
        d.line(q((1628, 186), (1692, 186)), fill=255, width=3 * k)
        d.line(q((1644, 172), (1640, 186)), fill=255, width=3 * k)
        d.line(q((1674, 172), (1678, 186)), fill=255, width=3 * k)

    img = over(img, mask(helicopter, 0.8), "03070a")
    lamps(img, [(1642, 178)], "d8f0ff", 5, 0.8)

    def crane(d, k, x, s, side):
        q = lambda a, b: ((x + side * a * s) * k, (horizon - b * s) * k)
        wd = lambda n: max(1, int(n * s * k))
        for a in (0, 120):
            d.line([q(a, 0), q(a + (12 if a == 0 else -12), 330)], fill=255, width=wd(11))
        for b in (90, 210):
            d.line([q(4, b), q(116, b)], fill=255, width=wd(8))
        d.line([q(4, 90), q(112, 210)], fill=255, width=wd(5))
        d.line([q(-120, 330), q(430, 330)], fill=255, width=wd(13))
        d.line([q(-120, 350), q(430, 350)], fill=255, width=wd(4))
        for a in range(-120, 430, 22):
            d.line([q(a, 330), q(a + 11, 350)], fill=255, width=wd(3))
            d.line([q(a + 11, 350), q(a + 22, 330)], fill=255, width=wd(3))
        d.line([q(60, 330), q(60, 470)], fill=255, width=wd(10))
        d.line([q(60, 468), q(420, 340)], fill=255, width=wd(4))
        d.line([q(60, 468), q(-112, 340)], fill=255, width=wd(4))
        d.line([q(300, 330), q(300, 190)], fill=255, width=wd(2))
        d.rectangle([min(q(280, 0)[0], q(320, 0)[0]), q(0, 192)[1], max(q(280, 0)[0], q(320, 0)[0]), q(0, 172)[1]], fill=255)

    img = over(img, mask(lambda d, k: (crane(d, k, 760, 0.55, 1), crane(d, k, 1320, 0.6, -1)), 1.2), "14262f")
    img = over(img, mask(lambda d, k: (crane(d, k, 170, 1.12, 1), crane(d, k, 1800, 1.0, -1))), "060d12")
    boxes = []
    for x in np.arange(-10, W, 86):  # stacked containers
        for lvl in range(int(rng.integers(0, 3)) + (1 if x < 560 or x > 1360 else 0)):
            boxes.append((x, horizon - 34 * (lvl + 1), x + 82, horizon - 34 * lvl - 2))
    for b in boxes:
        img = over(img, mask(lambda d, k: d.rectangle([c * k for c in b], fill=255)), ["0b161c", "160f0d", "0d1a22"][rng.integers(3)])
    tops = [(170 + 60 * 1.12, horizon - 470 * 1.12), (1800 - 60, horizon - 470), (760 + 33, horizon - 258), (1320 - 36, horizon - 282),
            (170 + 430 * 1.12, horizon - 340 * 1.12), (1800 - 430, horizon - 340)]
    lamps(img, tops, "ff3a28", 4, 0.9)
    lamps(img, [(x, horizon - 40 - rng.uniform(0, 70)) for x in np.linspace(40, 1880, 17)], "ffb45a", 4.5, 0.75)
    img = reflect(img, horizon, 0.6, 11)
    ripple = 0.86 + 0.14 * np.sin(Y / 3.1 + 2.2 * np.sin(X / 90 + Y / 17))
    img = np.where((Y >= horizon)[..., None], img * ripple[..., None], img)
    save("theme_harbour.jpg", img, rng)


if __name__ == "__main__":
    for i, make in enumerate((system246, arena, coast, ruins, harbour)):
        make(np.random.default_rng(246 + i))
