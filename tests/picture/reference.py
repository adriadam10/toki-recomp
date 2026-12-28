#!/usr/bin/env python3
# /// script
# dependencies = ["numpy", "pillow"]
# ///
"""The picture the board would show for a memory dump: what the native drawing is compared with.

Why: the native routines do not go through the board's sprite list and tile maps, so something has to say what the right
picture is. This reads them as the board's chips do (facts from MAME's src/mame/seibu/toki.cpp). For the tests only.
Usage: uv run tests/picture/reference.py game/toki.zip OUT.png DUMP.ram [DUMP.ram...]   (several: a sheet, 5 in a row)
"""

import sys
import zipfile
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

WIDTH, HEIGHT, TOP = 256, 224, 16


def bits(data):
    return np.unpackbits(np.frombuffer(data, dtype=np.uint8))


def tiles16(data):
    """16 x 16, four bits a dot, in two halves of 8 dots: each row of a half is four bytes."""
    b = bits(data).reshape(-1, 2, 16, 4, 8)  # tile, half, row, byte, bit
    b = b.reshape(-1, 2, 16, 32)
    out = np.zeros((len(b), 16, 16), dtype=np.uint8)
    for x in range(16):
        half, dot = x // 8, x % 8
        at = (3 - dot) if dot < 4 else 16 + 3 - (dot - 4)
        for weight, plane in zip((8, 4, 2, 1), (8, 12, 0, 4)):
            out[:, :, x] += b[:, half, :, at + plane] * weight
    return out


def chars8(first, second):
    a, b = (bits(d).reshape(-1, 8, 16) for d in (first, second))
    out = np.zeros((len(a), 8, 8), dtype=np.uint8)
    for x in range(8):
        at = (3 - x) if x < 4 else 8 + 3 - (x - 4)
        for weight, (half, plane) in zip((8, 4, 2, 1), ((b, 0), (b, 4), (a, 0), (a, 4))):
            out[:, :, x] += half[:, :, at + plane] * weight
    return out


class Graphics:
    def __init__(self, path):
        with zipfile.ZipFile(path) as rom:
            self.chars = chars8(rom.read("1.c5"), rom.read("2.c3"))
            self.sprites = tiles16(rom.read("toki_obj1.c20") + rom.read("toki_obj2.c22"))
            self.back = tiles16(rom.read("toki_bk1.cd8"))
            self.front = tiles16(rom.read("toki_bk2.ef8"))


def layer(tiles, words, size, colours):
    """A whole tile map as colour numbers, and where it is not see-through."""
    side = len(words) // 32
    grid = tiles[(words & 0xFFF) % len(tiles)]
    pens = grid.astype(np.uint16) + (words >> 12)[:, None, None] * 16 + colours
    join = lambda a: a.reshape(side, 32, size, size).swapaxes(1, 2).reshape(side * size, 32 * size)
    return join(pens), join(grid != 15)


def scroll_of(regs, first):
    x = ((regs[first + 6] & 0x7F) << 1) | ((regs[first + 6] & 0x80) >> 7) | ((regs[first + 5] & 0x10) << 4)
    y = ((regs[first + 13] & 0x10) << 4) + ((regs[first + 14] & 0x7F) << 1) + ((regs[first + 14] & 0x80) >> 7)
    return int(x), int(y)


def picture(dump, gfx):
    raw = np.frombuffer(dump, dtype=">u2").astype(np.uint16)
    ram, regs = raw[:0x8000], raw[0x8000:].astype(int)
    at = lambda a, n: ram[(a - 0x60000) // 2 : (a - 0x60000) // 2 + n]
    screen = np.zeros((256, 256), dtype=np.uint16)

    def draw(tiles, words, size, colours, scroll, opaque):
        pens, solid = layer(tiles, words, size, colours)
        pens, solid = (np.roll(p, (-scroll[1], -scroll[0]), (0, 1))[:256, :256] for p in (pens, solid))
        np.copyto(screen, pens, where=solid | opaque)

    planes = [(gfx.back, at(0x6E800, 1024), 0x200, scroll_of(regs, 0)), (gfx.front, at(0x6F000, 1024), 0x300, scroll_of(regs, 16))]
    if not regs[0x28] & 0x100:
        planes.reverse()
    for n, (tiles, words, colours, scroll) in enumerate(planes):
        draw(tiles, words, 16, colours, scroll, n == 0)
    listed = at(0x6D800, 1024).reshape(-1, 4).astype(int)
    for w0, w1, w2, w3 in listed[::-1]:
        if w2 == 0xF000 or w0 == 0xFFFF:
            continue
        x, y = (w2 + (w0 & 0xF0)) & 0x1FF, (w3 + ((w0 & 0xF) << 4)) & 0x1FF
        x, y = x - 512 if x > 256 else x, y - 512 if y > 256 else y
        tile = gfx.sprites[((w1 & 0xFFF) + ((w2 & 0x8000) >> 3)) % len(gfx.sprites)]
        tile = tile[:, ::-1] if w0 & 0x100 else tile
        x0, x1, y0, y1 = max(x, 0), min(x + 16, 256), max(y, 0), min(y + 16, 256)
        if x0 < x1 and y0 < y1:
            part = tile[y0 - y : y1 - y, x0 - x : x1 - x]
            np.copyto(screen[y0:y1, x0:x1], part + (w1 >> 12) * 16, where=part != 15, casting="unsafe")
    draw(gfx.chars, at(0x6F800, 1024), 8, 0x100, (0, 0), False)
    colours = at(0x6E000, 1024).astype(int)
    rgb = np.stack([(colours & 15) * 17, (colours >> 4 & 15) * 17, (colours >> 8 & 15) * 17], -1).astype(np.uint8)
    return Image.fromarray(rgb[screen][TOP : TOP + HEIGHT])


def main():
    gfx = Graphics(sys.argv[1])
    dumps = sys.argv[3:]
    pictures = [picture(Path(d).read_bytes(), gfx) for d in dumps]
    if len(pictures) > 1:
        rows = (len(pictures) + 4) // 5
        sheet = Image.new("RGB", (5 * (WIDTH + 4), rows * (HEIGHT + 14)), "gray")
        for n, (image, name) in enumerate(zip(pictures, dumps)):
            x, y = n % 5 * (WIDTH + 4), n // 5 * (HEIGHT + 14)
            sheet.paste(image, (x, y + 12))
            ImageDraw.Draw(sheet).text((x + 2, y), Path(name).stem, "white")
        pictures = [sheet]
    pictures[0].save(sys.argv[2])


if __name__ == "__main__":
    main()
