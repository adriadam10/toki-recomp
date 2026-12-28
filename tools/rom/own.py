"""What arcade/setup has to know of this game: its names, and the chips of its board, as MAME names them, with what is made of them."""

import sys
from array import array

APP = "toki-recomp"
COMMENT = "Toki, the arcade game, recompiled for PC"
COPY = "toki.zip"
SET = "Toki (World, set 1)"
CHIPS = {
    "6e.m10": 0x94015D91,  # the program: its even bytes and its odd ones, and the same from 40000 on
    "4e.k10": 0x531BD3EF,
    "5.m12": 0xD6A82808,
    "3.k12": 0xA01A5B10,
    "1.c5": 0x8AA964A2,  # the drawings: the letters, the figures, the back and the front
    "2.c3": 0x86E87E48,
    "toki_obj1.c20": 0xA27A80BA,
    "toki_obj2.c22": 0xFA687718,
    "toki_bk1.cd8": 0xFDAA5F4B,
    "toki_bk2.ef8": 0xD86AC664,
    "8.m3": 0x6C87C4C5,  # the sound: its program, its songs and its voices
    "7.m7": 0xA67969C4,
    "9.m1": 0xAE7A6B8B,
}
SOUND = ("8.m3", "7.m7", "9.m1")  # what tools/sound/convert.cpp reads


def program(chips: dict[str, bytes]) -> bytes:
    """As the processor sees it."""
    out = bytearray(0x60000)
    for name, start in (("6e.m10", 0), ("4e.k10", 1), ("5.m12", 0x40000), ("3.k12", 0x40001)):
        out[start : start + 2 * len(chips[name]) : 2] = chips[name]
    return bytes(out)


def byte_dots():
    """The dots of a byte, as the four bytes of a number: bit x of its two nibbles makes dot x, the low nibble the lesser weight."""
    dot = [[(b >> x & 1) | (b >> (4 + x) & 1) << 1 for x in range(4)] for b in range(256)]
    return [int.from_bytes(bytes(d), sys.byteorder) for d in dot]


LOW = byte_dots()
HIGH = [n << 2 for n in LOW]  # (no carry: a dot of these is at most 3)


def words(low: bytes, high: bytes) -> array:
    """Four dots for each pair of bytes, one with the two lesser bits of each dot and one with the two greater."""
    return array("I", (LOW[a] | HIGH[b] for a, b in zip(low, high, strict=True)))


def squares(data: bytes) -> bytes:
    """16 x 16 as two halves, left and right, of sixteen lines of eight dots."""
    lines = memoryview(words(data[::2], data[1::2])).cast("B").cast("Q")
    out = array("Q", bytes(len(lines) * 8))
    for y in range(16):
        out[y * 2 :: 32] = array("Q", lines[y::32])
        out[y * 2 + 1 :: 32] = array("Q", lines[y + 16 :: 32])
    return out.tobytes()


def drawings(chips: dict[str, bytes]) -> bytes:
    """4096 letters of 8 x 8, 8192 pieces of figures, 4096 of the back and 4096 of the front, of 16 x 16, a byte a dot."""
    return b"".join([words(chips["1.c5"], chips["2.c3"]).tobytes(), squares(chips["toki_obj1.c20"] + chips["toki_obj2.c22"]),
                     squares(chips["toki_bk1.cd8"]), squares(chips["toki_bk2.ef8"])])
