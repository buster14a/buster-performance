#!/usr/bin/env bash
# Read local text only. Never invoke the wrapper, controller or live report.
set -euo pipefail
export LC_ALL=C
[[ $# == 1 ]] || { echo "usage: bash $0 NEW_DIRECTORY" >&2; exit 2; }
record=$(cd "$(dirname "$0")/.." && pwd -P)
mkdir -- "$1"
out=$(cd "$1" && pwd -P)
cd "$record"
live=$record/../benchpress-clocks-6528-2026-12-27/live
sha256sum --check inputs.sha256
cc=${CC:-clang}
flags=(-std=c17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
       -Wstrict-prototypes -Wmissing-prototypes -Wformat=2 -Wcast-qual -Werror -O2)
if [[ ${SANITIZE:-0} == 1 ]]; then
    flags+=(-O1 -g -fno-sanitize-recover=all -fno-omit-frame-pointer -fsanitize=address,undefined)
elif [[ ${SANITIZE:-0} == memory ]]; then
    flags+=(-O1 -g -fno-omit-frame-pointer -fPIE -pie -fsanitize=memory)
else
    test "${SANITIZE:-0}" = 0
fi
for name in trace test compare witness bounds; do
    "$cc" "${flags[@]}" "analysis/$name.c" -lm -o "$out/$name"
done
(cd "$live" && "$out/trace") >"$out/trace.tsv"
"$out/test" >"$out/tests.txt"
cat "$out/tests.txt"
bash analysis/reject.sh "$out"
"$out/witness" "$live/holds.tsv" >"$out/witness.tsv"
"$out/bounds" "$live/holds.tsv" "$out/tails.tsv" >"$out/bounds.tsv"
for mode in main grid appointments sensitivity holdout replacements arrivals release slack confirmation; do
    echo "Replaying $mode"
    "$out/compare" "$live/holds.tsv" "$mode" >"$out/$mode.tsv"
done
for file in "$out"/*.tsv "$out/tests.txt"; do
    cmp "$file" "results/${file##*/}"
done
echo 'The trace, queue fixtures, loss witnesses, holdout and upper bounds match.'
