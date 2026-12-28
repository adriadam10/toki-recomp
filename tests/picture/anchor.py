#!/usr/bin/env python3
# /// script
# dependencies = ["numpy", "pillow"]
# ///
"""Check the C++ copy of the board's picture (chips.cpp) against reference.py, on pictures taken along a file of orders.

Why: compare.sh trusts chips.cpp for every picture, so something written apart, and by other means, has to vouch for it.
Usage: uv run tests/picture/anchor.py ORDERS [HOW_MANY]     (exit 1 if a picture is different)
Left out: the pictures whose view moved while they were shown, line by line, which a memory dump does not tell.
"""

import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
import reference
from PIL import Image


def main():
    lines = Path(sys.argv[1]).read_text().splitlines()
    many = int(sys.argv[2]) if len(sys.argv) > 2 else 60
    folder = Path("scratchpad/anchor") / Path(sys.argv[1]).stem
    folder.mkdir(parents=True, exist_ok=True)
    every = max(1, len(lines) // many)
    orders = []
    for n, line in enumerate(lines):
        orders.append(re.sub(r"^dump .*", "", line))
        if n % every == 0:
            orders += [f"dump {folder}/{n}.ram", f"picture {folder}/{n}.ppm"]
    subprocess.run(["build/live-chips", "extracted"], input="\n".join(orders) + "\n", text=True, check=True, stdout=subprocess.DEVNULL)
    gfx = reference.Graphics("game/toki.zip")
    numbers = range(0, len(lines), every)

    def same(n):
        dump = (folder / f"{n}.ram").read_bytes()
        if dump[-1]:
            return None
        right = np.array(reference.picture(dump, gfx))
        return bool((right == np.array(Image.open(folder / f"{n}.ppm"))).all())

    with ThreadPoolExecutor() as pool:
        found = list(pool.map(same, numbers))
    wrong = [n for n, ok in zip(numbers, found) if ok is False]
    print(f"{len(numbers)} pictures, {found.count(None)} left out, {len(wrong)} different", *wrong)
    sys.exit(bool(wrong))


if __name__ == "__main__":
    main()
