#!/usr/bin/env bash
# Play the same orders in the game and in the program that still writes to the board's memory, and compare every picture and
# the game's memory after it. Why: the native drawing has to show what the board did, and this says so picture by picture.
# Usage: tests/picture/compare.sh ORDERS [ORDERS...]     (files of orders for arcade/tests/run/live.cpp; each its own game, at once)
# Needs arcade/setup/translate.sh --chips and the targets live and live-chips. Exit 1 if anything differs.
set -euo pipefail
cd "$(dirname "$0")/../.."
dir=scratchpad/compare
mkdir -p "$dir"
one() {
    local name
    name=$(basename "$1")
    for build in live live-chips; do
        # (the board's side only changes with its program or the orders)
        [[ $build != live-chips || ! $dir/$name.$build -nt build/$build || ! $dir/$name.$build -nt $1 ]] || continue
        { echo "sums $dir/$name.$build"; cat "$1"; } | "build/$build" extracted > "$dir/$name.$build.log" 2>&1 &
    done
    wait
    # (a game that stopped says why in its log)
    grep -h '^toki:' "$dir/$name".live*.log | sed "s|^|$name: |" || true
    paste -d' ' "$dir/$name.live" "$dir/$name.live-chips" | awk -v name="$name" '
        NF < 6 { short++; next }
        $2 != $5 { seen++; if (seen <= 5) printf "%s: picture %s is different\n", name, $1 }
        $3 != $6 { memory++; if (memory == 1) printf "%s: the memory is different from picture %s on\n", name, $1 }
        END { printf "%s: %d pictures, %d different, %d with other memory, %d only in one\n", name, NR - short, seen, memory, short
              exit seen + memory + short > 0 || NR == 0 }'
}
status=0
pids=()
for orders in "$@"; do
    one "$orders" &
    pids+=($!)
done
for pid in "${pids[@]}"; do
    wait "$pid" || status=1
done
exit "$status"
