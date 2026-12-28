#!/usr/bin/env bash
# The orders that play a stretch of any of the game's 66 areas, for live.cpp, picture/compare.sh and mame/compare.py.
# Why: played from the start, a game of orders does not get past the first stage, and the lightning of the fifth stopped the program.
# Usage: tests/run/area.sh AREA > FILE        AREA: 0 to 65, counted through the whole game
#        tests/run/area.sh all FOLDER         a file for each
set -euo pipefail
starts=(0 10 18 35 47 60) last=65  # the first area of each stage
if [ "${1:-}" = all ]; then
    mkdir -p "$2"
    for ((area = 0; area <= last; area++)); do "$0" "$area" > "$2/$(printf 'area%02d' "$area").orders"; done
    exit
fi
area=${1:?usage: tests/run/area.sh AREA, or all FOLDER} stage=0
for n in "${!starts[@]}"; do ((area < starts[n])) || stage=$n; done
say() { printf '%s\n' "$@"; }
at=$(printf 'poke 60A61 %X' "$area")
say "run 5200" coin "run 60" "hold start 5"
if ((stage == 0)); then
    say "run 30" "$at" "run 670"
else  # (the stage before is given as ended, and the area is changed while the map is shown)
    say "run 700" "poke 60A60 $((stage - 1))" "poke 60A61 0" "poke 60A5E 40" "run 500" "$at" "run 500"
fi
for _ in {1..10}; do
    say "poke 60A5F 5" "hold right 50" "hold right+jump 25" "hold shoot 4" "hold up+shoot 6" "hold right+shoot 6" "hold left 20" "run 9"
done
