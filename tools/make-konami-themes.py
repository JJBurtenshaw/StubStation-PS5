#!/usr/bin/env python3
"""The backgrounds of KonamiStation's own themes (src/ui/theme.c), drawn from nothing, no picture taken from anywhere:

  systems/konami/assets/shelf_attract.jpg     pale silver, orange arcs, fine technical lines and halftone dots
  systems/konami/assets/shelf_versus.jpg      brushed midnight blue cut by leaning red, amber and silver lines
  systems/konami/assets/shelf_operation.jpg   gunmetal green map lines, range marks and amber brackets

  python3 tools/make-konami-themes.py

SPDX-License-Identifier: GPL-3.0-or-later
"""

import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parent.parent / "systems" / "konami" / "assets"
W, H = 1920, 1080


def vgrad(c0, c1, c2=None):
    y = np.linspace(0, 1, H)[:, None]
    a, b = np.array(c0), np.array(c1)
    g = a + (b - a) * y if c2 is None else np.where(y < 0.5, a + (b - a) * y * 2, b + (np.array(c2) - b) * (y * 2 - 1))
    return Image.fromarray(np.repeat(g[:, None, :], W, 1).round().astype("uint8"))


def aa():
    return Image.new("L", (W * 2, H * 2), 0)


def comp(im, mask, col, a=1.0):
    m = mask.resize((W, H), Image.LANCZOS) if mask.size != (W, H) else mask
    if a < 1:
        m = m.point(lambda v: int(v * a))
    im.paste(Image.new("RGB", (W, H), col), (0, 0), m)


def glow(im, mask, col, r, a):
    q = (
        mask.resize((W // 4, H // 4))
        .filter(ImageFilter.GaussianBlur(r / 4))
        .resize((W, H), Image.BICUBIC)
        .point(lambda v: min(255, int(v * a)))
    )
    im.paste(ImageChops.add(im, Image.new("RGB", (W, H), col)), (0, 0), q)


S = 0.42  # slant dx per dy, leaning "/"


def band(d, x, w, fill=255, y0=0, y1=H):
    p = lambda X, Y: ((X + (H / 2 - Y) * S) * 2, Y * 2)
    d.polygon([p(x, y0), p(x + w, y0), p(x + w, y1), p(x, y1)], fill=fill)


def versus():
    im = vgrad((14, 24, 54), (17, 30, 66), (7, 11, 26))
    for x, w, c, a in (
        (-260, 430, (30, 52, 104), 0.55),
        (170, 520, (10, 18, 44), 0.6),
        (1250, 330, (26, 45, 92), 0.55),
        (1580, 620, (9, 15, 36), 0.75),
    ):
        m = aa()
        band(ImageDraw.Draw(m), x, w)
        comp(im, m, c, a)
    # brushed metal grain
    rng = np.random.default_rng(3)
    n = rng.normal(0, 1, (H, W // 24))
    n = (
        np.asarray(
            Image.fromarray(((n - n.min()) / (n.max() - n.min()) * 255).astype("uint8")).resize((W, H), Image.BICUBIC)
        ).astype("int16")
        - 128
    )
    im = Image.fromarray(np.clip(np.asarray(im).astype("int16") + (n // 14)[..., None], 0, 255).astype("uint8"))

    def slash(x, w, c0, c1, g=0.5):
        m = aa()
        band(ImageDraw.Draw(m), x, w)
        m = m.resize((W, H), Image.LANCZOS)
        glow(im, m, c0, 46, g)
        im.paste(vgrad(c0, c1), (0, 0), m)

    slash(120, 9, (255, 184, 40), (226, 28, 38))
    slash(140, 34, (238, 44, 40), (140, 12, 30), 0.35)
    slash(186, 4, (222, 228, 238), (120, 130, 150), 0.15)
    slash(1590, 4, (222, 228, 238), (120, 130, 150), 0.15)
    slash(1606, 34, (238, 44, 40), (140, 12, 30), 0.35)
    slash(1652, 9, (255, 184, 40), (226, 28, 38))
    # calmer under the text rows: top and bottom
    v = np.ones(H)
    y = np.arange(H)
    v *= 1 - 0.72 * np.clip((190 - y) / 110, 0, 1)
    v *= 1 - 0.72 * np.clip((y - 820) / 160, 0, 1)
    return Image.fromarray((np.asarray(im) * v[:, None, None]).astype("uint8"))


def attract():
    im = vgrad((246, 248, 250), (222, 228, 234), (196, 204, 213))
    m = aa()
    d = ImageDraw.Draw(m)
    cx, cy = 960, 560
    for r, w in ((300, 2), (318, 10), (470, 2), (640, 2), (655, 2), (860, 3)):
        d.ellipse([(cx - r) * 2, (cy - r) * 2, (cx + r) * 2, (cy + r) * 2], outline=255, width=w * 2)
    for i in range(180):
        a = math.radians(i * 2)
        r0, r1 = (676, 700 if i % 5 else 724)
        d.line(
            [
                ((cx + r0 * math.cos(a)) * 2, (cy + r0 * math.sin(a)) * 2),
                ((cx + r1 * math.cos(a)) * 2, (cy + r1 * math.sin(a)) * 2),
            ],
            fill=255,
            width=4,
        )
    comp(im, m, (140, 152, 166), 0.5)
    m = aa()
    d = ImageDraw.Draw(m)
    for r, w, a0, a1 in ((560, 44, 150, 232), (560, 44, 330, 398), (780, 16, 195, 250), (780, 16, -30, 24)):
        d.arc([(cx - r) * 2, (cy - r) * 2, (cx + r) * 2, (cy + r) * 2], a0, a1, fill=255, width=w * 2)
    comp(im, m, (240, 92, 20), 0.92)
    m = aa()
    d = ImageDraw.Draw(m)
    r = 600
    d.arc([(cx - r) * 2, (cy - r) * 2, (cx + r) * 2, (cy + r) * 2], 156, 226, fill=255, width=16)
    d.arc([(cx - r) * 2, (cy - r) * 2, (cx + r) * 2, (cy + r) * 2], 336, 392, fill=255, width=16)
    comp(im, m, (200, 24, 34), 0.95)
    m = aa()
    d = ImageDraw.Draw(m)
    for gx in range(48):  # halftone, fading in from the corners
        for gy in range(27):
            x, y = gx * 40 + 20, gy * 40 + 20
            k = max(0, (abs(x - cx) / 960) ** 2.2 - 0.35)
            rr = k * 13
            if rr > 0.8:
                d.ellipse([(x - rr) * 2, (y - rr) * 2, (x + rr) * 2, (y + rr) * 2], fill=255)
    comp(im, m, (150, 162, 176), 0.38)
    v = Image.fromarray((np.clip((np.arange(H) - 900) / 90, 0, 1) * 235).astype("uint8")[:, None].repeat(W, 1))
    im.paste(Image.new("RGB", (W, H), (214, 220, 227)), (0, 0), v)
    v = Image.fromarray((np.clip((140 - np.arange(H)) / 70, 0, 1) * 225).astype("uint8")[:, None].repeat(W, 1))
    im.paste(Image.new("RGB", (W, H), (238, 241, 244)), (0, 0), v)
    return im


def operation():
    im = vgrad((20, 32, 28), (27, 43, 37), (8, 13, 12))
    rng = np.random.default_rng(11)
    f = np.zeros((H, W), "float32")
    for n, a in ((4, 1), (8, 0.4), (16, 0.12)):
        f += a * np.asarray(Image.fromarray(rng.random((n, n * 2)).astype("float32")).resize((W, H), Image.BICUBIC))
    g = (f * 22) % 1
    gy, gx = np.gradient(f * 22)
    s = np.hypot(gx, gy) + 1e-4
    d = np.minimum(g, 1 - g) / s
    m = np.clip(1.3 - d, 0, 1)
    maj = (np.round(f * 22) % 5) == 0
    comp(im, Image.fromarray((m * 255 * np.where(maj, 0.42, 0.2)).astype("uint8")), (120, 176, 150))
    m = aa()
    d = ImageDraw.Draw(m)
    cx, cy = 960, 560
    for r in (330, 520, 760):
        d.ellipse([(cx - r) * 2, (cy - r) * 2, (cx + r) * 2, (cy + r) * 2], outline=255, width=4)
    d.line([0, cy * 2, W * 2, cy * 2], fill=255, width=3)
    d.line([cx * 2, 0, cx * 2, H * 2], fill=255, width=3)
    for i in range(-24, 25):
        l = 14 if i % 4 else 28
        d.line([(cx + i * 40) * 2, (cy - l / 2) * 2, (cx + i * 40) * 2, (cy + l / 2) * 2], fill=255, width=4)
    for i in range(-14, 14):
        l = 14 if i % 4 else 28
        d.line([(cx - l / 2) * 2, (cy + i * 40) * 2, (cx + l / 2) * 2, (cy + i * 40) * 2], fill=255, width=4)
    comp(im, m, (150, 196, 172), 0.3)
    m = aa()
    d = ImageDraw.Draw(m)
    for sx, sy in ((1, 1), (-1, 1), (1, -1), (-1, -1)):
        x = 70 if sx > 0 else W - 70
        y = 160 if sy > 0 else 900
        d.line([x * 2, y * 2, (x + sx * 90) * 2, y * 2], fill=255, width=10)
        d.line([x * 2, y * 2, x * 2, (y + sy * 90) * 2], fill=255, width=10)
    r = 520
    d.arc([(cx - r) * 2, (cy - r) * 2, (cx + r) * 2, (cy + r) * 2], 200, 236, fill=255, width=16)
    d.arc([(cx - r) * 2, (cy - r) * 2, (cx + r) * 2, (cy + r) * 2], -8, 20, fill=255, width=16)
    comp(im, m, (255, 176, 0), 0.9)
    yy, xx = np.mgrid[0:H, 0:W]
    v = 1 - 0.5 * np.clip((np.hypot((xx - cx) / 1.5, yy - cy) - 420) / 520, 0, 1)
    v = v * (1 - 0.6 * np.clip((yy - 880) / 100, 0, 1))
    return Image.fromarray((np.asarray(im) * v[..., None]).astype("uint8"))


if __name__ == "__main__":
    for name, make in (("attract", attract), ("versus", versus), ("operation", operation)):
        make().save(OUT / f"shelf_{name}.jpg", quality=93, subsampling=0)
        print("wrote", OUT / f"shelf_{name}.jpg")
