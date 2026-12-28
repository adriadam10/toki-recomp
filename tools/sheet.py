#!/usr/bin/env -S uv run --script
# /// script
# dependencies = ["pillow"]
# ///
"""Several pictures in one, each with its name, to look at them at once; and what is different between them.

Usage: tools/sheet.py OUT.png PICTURE... [--diff] [--scale N] [--columns N]
  Any format: the .ppm of build/live, PNG. --diff: each one after the first is followed by where it differs from the first, in red, and
  how many dots do"""

import argparse
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw

LABEL = 14


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("pictures", nargs="+", type=Path)
    ap.add_argument("--diff", action="store_true")
    ap.add_argument("--scale", type=int, default=1)
    ap.add_argument("--columns", type=int, default=0)
    args = ap.parse_args()
    cells = [(p.stem, Image.open(p).convert("RGB")) for p in args.pictures]
    if args.diff:
        first, rest, cells = cells[0][1], cells[1:], cells[:1]
        for name, picture in rest:
            if picture.size != first.size:
                ap.error(f"{name} is {picture.size} and {args.pictures[0].stem} is {first.size}: they cannot be compared")
            apart = ImageChops.difference(first, picture).split()
            where = ImageChops.lighter(ImageChops.lighter(*apart[:2]), apart[2]).point(lambda v: 255 if v else 0)
            faint = Image.blend(picture, Image.new("RGB", picture.size), 0.7)
            faint.paste((255, 0, 0), mask=where)
            dots = where.histogram()[255]
            cells += [(name, picture), (f"{dots} dots differ" if dots else "the same", faint)]
    columns = args.columns or min(len(cells), 3 if args.diff else 4)
    wide = max(p.width for _, p in cells) * args.scale
    high = max(p.height for _, p in cells) * args.scale + LABEL
    sheet = Image.new("RGB", (wide * columns, high * -(-len(cells) // columns)), (40, 40, 40))
    draw = ImageDraw.Draw(sheet)
    for n, (name, picture) in enumerate(cells):
        x, y = n % columns * wide, n // columns * high
        draw.text((x + 2, y + 1), name, fill="white")
        sheet.paste(picture.resize((picture.width * args.scale, picture.height * args.scale), Image.Resampling.NEAREST), (x, y + LABEL))
    sheet.save(args.out)


if __name__ == "__main__":
    main()
