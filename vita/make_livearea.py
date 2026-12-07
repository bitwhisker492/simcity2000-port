"""Draws the LiveArea pictures of the Vita build (original artwork: a small isometric skyline).

The Vita wants 8-bit indexed PNGs, so this writes them by hand with zlib (standard library only).
Usage: python3 -I vita/make_livearea.py   (writes vita/sce_sys/...)
"""
import os
import struct
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))


def write_png(path, w, h, pixels, palette):
    """pixels: list of rows of palette indices; palette: list of (r, g, b), at most 256."""
    def chunk(tag, data):
        c = struct.pack(">I", len(data)) + tag + data
        return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    raw = b"".join(b"\x00" + bytes(row) for row in pixels)
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 3, 0, 0, 0))
    png += chunk(b"PLTE", b"".join(bytes(c) for c in palette))
    png += chunk(b"IDAT", zlib.compress(raw, 9))
    png += chunk(b"IEND", b"")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(png)


class Canvas:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.palette = []
        self.index = {}
        self.px = [[0] * w for _ in range(h)]

    def color(self, rgb):
        rgb = tuple(max(0, min(255, int(v))) for v in rgb)
        if rgb not in self.index:
            assert len(self.palette) < 256
            self.index[rgb] = len(self.palette)
            self.palette.append(rgb)
        return self.index[rgb]

    def put(self, x, y, rgb):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[y][x] = self.color(rgb)

    def sky(self, top, bottom, steps=48):
        for y in range(self.h):
            t = round(y / max(1, self.h - 1) * steps) / steps
            c = tuple(a + (b - a) * t for a, b in zip(top, bottom))
            ci = self.color(c)
            self.px[y] = [ci] * self.w

    def block(self, cx, base, half, height, top, left, right):
        """An isometric box: footprint a diamond of half-width `half` (half-height half/2) at base y, `height` tall."""
        hh = half // 2
        for x in range(cx - half, cx + half + 1):
            dx = abs(x - cx)
            edge = hh - dx // 2   # diamond half-height at this column
            side = left if x < cx else right
            for y in range(base - height - edge, base + edge + 1):
                in_top = y <= base - height + edge
                self.put(x, y, top if in_top else side)
        # windows on the two visible faces
        for x in range(cx - half + 3, cx + half - 2, 4):
            dx = abs(x - cx)
            edge = hh - dx // 2
            for y in range(base - height + edge + 4, base + edge - 3, 6):
                if (x * 7 + y * 3) % 5 != 0:
                    self.put(x, y, (255, 226, 140))
                    self.put(x, y + 1, (255, 226, 140))


def city(c, ground_y, scale):
    """A row of towers along the horizon, then the green ground."""
    for y in range(ground_y, c.h):
        t = (y - ground_y) / max(1, c.h - ground_y)
        g = c.color((40 + 20 * t, 110 - 30 * t, 50))
        for x in range(c.w):
            c.px[y][x] = g
    towers = [(0.08, 3, 6), (0.18, 4, 10), (0.27, 3, 7), (0.36, 5, 15), (0.47, 4, 11), (0.56, 6, 19),
              (0.66, 4, 9), (0.75, 5, 13), (0.85, 3, 8), (0.93, 4, 6)]
    shades = [((206, 214, 226), (120, 132, 156), (86, 96, 120)), ((230, 196, 160), (160, 110, 80), (120, 80, 60)),
              ((190, 220, 210), (90, 140, 130), (60, 104, 98))]
    for i, (fx, half, height) in enumerate(towers):
        top, left, right = shades[i % 3]
        c.block(int(fx * c.w), ground_y + int(scale * 2), half * scale, height * scale, top, left, right)


def main():
    out = os.path.join(HERE, "sce_sys")

    icon = Canvas(128, 128)
    icon.sky((30, 60, 140), (130, 180, 230), 24)
    city(icon, 96, 2)
    write_png(os.path.join(out, "icon0.png"), 128, 128, icon.px, icon.palette)

    bg = Canvas(840, 500)
    bg.sky((16, 30, 80), (240, 150, 90), 64)
    city(bg, 380, 7)
    write_png(os.path.join(out, "livearea", "contents", "bg.png"), 840, 500, bg.px, bg.palette)

    st = Canvas(280, 158)
    st.sky((20, 40, 110), (110, 170, 230), 32)
    city(st, 118, 2)
    write_png(os.path.join(out, "livearea", "contents", "startup.png"), 280, 158, st.px, st.palette)
    print("LiveArea pictures written to", out)


if __name__ == "__main__":
    main()
