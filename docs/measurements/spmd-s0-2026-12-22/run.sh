#!/bin/sh
# run.sh BIN OUT REP...: on the 9700X, one process a hold of the lock, pinned to CPU 2, the variants in an order shuffled for each
# repeat. Writes OUT/ARCH-PAD-SHIFT-REP.tsv.
set -eu
BIN=$1
OUT=$2
shift 2
export EXCLUSIVE_OWNER=${EXCLUSIVE_OWNER:-claude-spmd-s0}
export EXCLUSIVE_TITLE=${EXCLUSIVE_TITLE:-SPMD S0: ceilings and defaults for the vector pass}
export EXCLUSIVE_LINK=${EXCLUSIVE_LINK:-https://github.com/buster14a/buster/issues/5520}
mkdir -p "$OUT"
for rep in "$@"; do
    for arch in v4 znver5; do
        for pad in 0 16 32 48; do
            for shift in 0 4; do
                echo "$arch $pad $shift"
            done
        done
    done | shuf --random-source="$BIN/sizes-v4.tsv" > "$OUT/order-$rep"
    while read -r arch pad shift; do
        out=$OUT/$arch-$pad-$shift-$rep.tsv
        [ -s "$out" ] && continue
        status=0
        "$HOME/buster-fast-bench/exclusive.sh" timeout 100 taskset -c 2 "$BIN/s0-$arch-$pad" time "$shift" all "$rep" \
            > "$out.part" 2>> "$OUT/stderr.txt" < /dev/null || status=$?
        echo "$(date -u +%FT%TZ) $arch $pad $shift $rep exit $status lines $(wc -l < "$out.part")" >> "$OUT/log.txt"
        [ "$status" = 0 ] && mv "$out.part" "$out"
    done < "$OUT/order-$rep"
done
echo "run.sh done" >> "$OUT/log.txt"
