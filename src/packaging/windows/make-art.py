#!/usr/bin/env python3
"""Draws the Windows installer art from the Celestial One moon emblem (the round badge on the
cabinet, drawMoonEmblem in src/shared/ui/StackBackground.cpp; colours from src/shared/ui/Theme.h).

Writes into src/packaging/windows/art/ (committed; re-run after changing the emblem):
  setup.ico          installer and uninstaller icon (16..256 px)
  wizard-*.bmp       left picture on the welcome/finish pages (one per DPI scale)
  wizard-small-*.bmp emblem in the top right corner of the other pages (one per DPI scale)

Plain Python 3, no dependencies: every shape is a circle, ring or star polygon, rasterised with
4x4 supersampling.
"""

import os
import struct
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "art")

# Theme.h colours (r, g, b)
PANEL = (0x10, 0x13, 0x18)
SILVER = (0xCD, 0xD6, 0xE0)
MOON = (0xF2, 0xC1, 0x4E)
STAR = (0xEF, 0xE7, 0xCF)
STAR_BLUE = (0x9F, 0xD3, 0xFF)
STAR_PINK = (0xFF, 0xB3, 0xA7)
SKY_LOW = (0x1C, 0x22, 0x33)  # bottom of the wizard picture's gradient

SS = 4  # supersampling per axis


class Canvas:
    """RGBA float canvas, painter's algorithm."""

    def __init__(self, w, h, bg=None):
        self.w, self.h = w, h
        a = 1.0 if bg else 0.0
        c = bg or (0, 0, 0)
        self.px = [[c[0] / 255, c[1] / 255, c[2] / 255, a] for _ in range(w * h)]

    def fill(self, inside, bbox, colour, opacity=1.0):
        """inside(x, y) -> bool in pixel coordinates; bbox = (x0, y0, x1, y1)."""
        x0, y0, x1, y1 = bbox
        cr, cg, cb = (v / 255 for v in colour)
        for py in range(max(0, int(y0) - 1), min(self.h, int(y1) + 2)):
            for px in range(max(0, int(x0) - 1), min(self.w, int(x1) + 2)):
                hits = 0
                for sy in range(SS):
                    for sx in range(SS):
                        if inside(px + (sx + 0.5) / SS, py + (sy + 0.5) / SS):
                            hits += 1
                if not hits:
                    continue
                a = opacity * hits / (SS * SS)
                p = self.px[py * self.w + px]
                out_a = a + p[3] * (1 - a)
                for i, c in enumerate((cr, cg, cb)):
                    p[i] = (c * a + p[i] * p[3] * (1 - a)) / out_a
                p[3] = out_a

    def circle(self, cx, cy, r, colour, opacity=1.0):
        r2 = r * r
        self.fill(lambda x, y: (x - cx) ** 2 + (y - cy) ** 2 <= r2,
                  (cx - r, cy - r, cx + r, cy + r), colour, opacity)

    def ring(self, cx, cy, r, width, colour, opacity=1.0):
        lo, hi = (r - width / 2) ** 2, (r + width / 2) ** 2
        self.fill(lambda x, y: lo <= (x - cx) ** 2 + (y - cy) ** 2 <= hi,
                  (cx - r - width, cy - r - width, cx + r + width, cy + r + width), colour, opacity)

    def sparkle(self, cx, cy, size, colour):
        """Four-pointed star (drawStar in StackBackground.cpp): tips at `size`, waist at size / 4."""
        def inside(x, y):
            # One quadrant of the star is the quad (0,0)-(4,0)-(1,1)-(0,4) in units of size / 4.
            dx, dy = abs(x - cx) * 4 / size, abs(y - cy) * 4 / size
            return dx + 3 * dy <= 4 or 3 * dx + dy <= 4
        self.fill(inside, (cx - size, cy - size, cx + size, cy + size), colour)

    def rgba8(self):
        return [tuple(max(0, min(255, round(v * 255))) for v in p) for p in self.px]


def emblem(c, cx, cy, r):
    """drawMoonEmblem: base radius 31 (layout::kCrestR); strokes kept at least 1 px."""
    s = r / 31.0
    c.circle(cx, cy, r, PANEL)
    c.ring(cx, cy, r - max(0.75 * s, 0.5), max(1.5 * s, 1.0), SILVER)
    c.ring(cx, cy, r - 5 * s, max(1.0 * s, 0.8), SILVER, 0.45)
    c.circle(cx - 2 * s, cy + 1 * s, 17 * s, MOON)
    c.circle(cx + 5 * s, cy - 4 * s, 14 * s, PANEL)
    c.circle(cx + 11 * s, cy - 11 * s, 2 * s, MOON)
    c.circle(cx + 17 * s, cy + 1 * s, 1.3 * s, STAR_BLUE)
    c.circle(cx + 5 * s, cy - 20 * s, 1.2 * s, STAR_PINK)
    c.circle(cx + 15 * s, cy + 12 * s, 1.0 * s, STAR_BLUE)


class Lcg:
    def __init__(self, seed):
        self.state = seed

    def next(self):
        self.state = (self.state * 1664525 + 1013904223) & 0xFFFFFFFF
        return self.state / 4294967296.0


def wizard_picture(w, h):
    """Night sky with stars and the emblem; opaque."""
    scale = w / 164.0
    c = Canvas(w, h)
    for y in range(h):
        t = y / (h - 1)
        col = [(PANEL[i] + (SKY_LOW[i] - PANEL[i]) * t) / 255 for i in range(3)]
        for x in range(w):
            c.px[y * w + x] = col + [1.0]
    cx, cy, r = w / 2, h * 0.40, 50 * scale
    rng = Lcg(11)
    for _ in range(70):
        x, y, size = rng.next() * w, rng.next() * h, rng.next()
        if (x - cx) ** 2 + (y - cy) ** 2 < (r + 10 * scale) ** 2:
            continue
        if size > 0.93:
            c.sparkle(x, y, 4 * scale, STAR)
        else:
            c.circle(x, y, (0.4 + size * 1.1) * scale, STAR, 0.25 + size * 0.7)
    emblem(c, cx, cy, r)
    return c


def wizard_small(w, h):
    """Emblem on a transparent background."""
    c = Canvas(w, h)
    emblem(c, w / 2, h / 2, min(w, h) / 2 - 1)
    return c


def icon_image(n):
    c = Canvas(n, n)
    emblem(c, n / 2, n / 2, n / 2 - max(0.5, n / 64))
    return c


# ---- file formats ----------------------------------------------------------------------------

def bmp32(c):
    """32-bit BMP, bottom-up, straight (non-premultiplied) alpha: WizardImageAlphaFormat=defined."""
    rows = []
    data = c.rgba8()
    for y in range(c.h - 1, -1, -1):
        rows.append(b"".join(struct.pack("BBBB", p[2], p[1], p[0], p[3])
                             for p in data[y * c.w:(y + 1) * c.w]))
    pixels = b"".join(rows)
    header = struct.pack("<IiiHHIIiiII", 40, c.w, c.h, 1, 32, 0, len(pixels), 2835, 2835, 0, 0)
    return struct.pack("<2sIHHI", b"BM", 14 + len(header) + len(pixels), 0, 0, 14 + len(header)) + header + pixels


def png(c):
    data = c.rgba8()
    raw = b"".join(b"\x00" + b"".join(bytes(p) for p in data[y * c.w:(y + 1) * c.w]) for y in range(c.h))

    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body))

    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", c.w, c.h, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def ico_dib(c):
    """Classic ICO entry: BITMAPINFOHEADER (double height) + BGRA rows + AND mask."""
    data = c.rgba8()
    xor = b"".join(b"".join(struct.pack("BBBB", p[2], p[1], p[0], p[3]) for p in data[y * c.w:(y + 1) * c.w])
                   for y in range(c.h - 1, -1, -1))
    mask_row = ((c.w + 31) // 32) * 4
    mask = b"\x00" * (mask_row * c.h)
    header = struct.pack("<IiiHHIIiiII", 40, c.w, c.h * 2, 1, 32, 0, len(xor) + len(mask), 0, 0, 0, 0)
    return header + xor + mask


def ico(sizes):
    images = [(n, png(icon_image(n)) if n >= 256 else ico_dib(icon_image(n))) for n in sizes]
    out = struct.pack("<HHH", 0, 1, len(images))
    offset = 6 + 16 * len(images)
    for n, blob in images:
        out += struct.pack("<BBBBHHII", n % 256, n % 256, 0, 0, 1, 32, len(blob), offset)
        offset += len(blob)
    return out + b"".join(blob for _, blob in images)


# Inno Setup's recommended sizes per DPI scale (100, 125, 150, 175, 200 %; 250 % would exceed the 1 MB pre-commit limit).
WIZARD = [(164, 314), (192, 386), (246, 459), (273, 556), (328, 628)]
WIZARD_SMALL = [(55, 55), (64, 68), (83, 80), (92, 97), (110, 106), (138, 140)]


def main():
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, "setup.ico"), "wb") as f:
        f.write(ico([16, 20, 24, 32, 40, 48, 64, 128, 256]))
    for w, h in WIZARD:
        with open(os.path.join(OUT, f"wizard-{w}x{h}.bmp"), "wb") as f:
            f.write(bmp32(wizard_picture(w, h)))
    for w, h in WIZARD_SMALL:
        with open(os.path.join(OUT, f"wizard-small-{w}x{h}.bmp"), "wb") as f:
            f.write(bmp32(wizard_small(w, h)))


if __name__ == "__main__":
    main()
