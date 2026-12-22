#!/bin/sh
# run.sh BIN OUT REP...: on the 9700X. One hold of the lock, of well under two minutes, runs one build's eight variants (four
# placements, two offsets of the buffers) one after another in an order shuffled for each repeat, pinned to CPU 2.
# Writes OUT/ARCH-PAD-SHIFT-REP.tsv.
set -eu
if [ "$1" = --inside ]; then
    BIN=$2 OUT=$3 arch=$4 rep=$5
    for pad in 0 16 32 48; do
        for shift in 0 4; do
            echo "$pad $shift"
        done
    done | shuf --random-source="$BIN/sizes-$arch.tsv" > "$OUT/order-$arch-$rep"
    while read -r pad shift; do
        out=$OUT/$arch-$pad-$shift-$rep.tsv
        status=0
        taskset -c 2 "$BIN/s0-$arch-$pad" time "$shift" all "$rep$pad" > "$out.part" < /dev/null || status=$?
        echo "$(date -u +%FT%TZ) $arch $pad $shift $rep exit $status lines $(wc -l < "$out.part")" >> "$OUT/log.txt"
        [ "$status" = 0 ] && mv "$out.part" "$out"
    done < "$OUT/order-$arch-$rep"
    exit 0
fi
BIN=$1
OUT=$2
shift 2
export EXCLUSIVE_OWNER=${EXCLUSIVE_OWNER:-claude-spmd-s0}
export EXCLUSIVE_TITLE=${EXCLUSIVE_TITLE:-SPMD S0: ceilings and defaults for the vector pass}
export EXCLUSIVE_LINK=${EXCLUSIVE_LINK:-https://github.com/buster14a/buster/issues/5520}
mkdir -p "$OUT"
for rep in "$@"; do
    for arch in znver5 v4; do
        status=0
        "$HOME/buster-fast-bench/exclusive.sh" timeout 115 "$0" --inside "$BIN" "$OUT" "$arch" "$rep" 2>> "$OUT/stderr.txt" < /dev/null || status=$?
        echo "$(date -u +%FT%TZ) hold $arch $rep exit $status" >> "$OUT/log.txt"
    done
done
echo "run.sh done" >> "$OUT/log.txt"
