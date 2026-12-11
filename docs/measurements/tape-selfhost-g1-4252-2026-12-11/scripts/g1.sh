#!/bin/bash
# g1.sh MODE ROUND: #4252's G1. Compiles the self-host bootstrap's units one at a time as tools/ci/selfhost.c's
# compile() does (--lanes 1, the Release flags less -O3/-Wall/-Werror, -c, SOURCE_DATE_EPOCH, LC_ALL=C, TZ=UTC), pinned
# to CPU 2, by the tape path (MODE tape, the default), the full pipeline (MODE full, --no-tape) or the full pipeline without
# Tier 0's inlining (MODE noinline, --no-tape --tier0-no-inline). Prints a line a unit
# (mode, round, unit, ns, status, writer) and the total. Outputs on /dev/shm.
set -u
T=$HOME/buster-fast-bench/4252-claude/p16-tree
G=$HOME/buster-fast-bench/4252-claude/g1
C=$G/compiler
mode=$1
round=$2
out=/dev/shm/claude-4252-g1/$mode-$round
rm -rf "$out" && mkdir -p "$out"
extra=()
[ "$mode" = full ] && extra=(--no-tape)
[ "$mode" = noinline ] && extra=(--no-tape --tier0-no-inline)
mapfile -d "" -t all < "$G/flags.argv"
flags=()
for f in "${all[@]}"; do
    case "$f" in -O3 | -Wall | -Werror) ;; *) flags+=("$f") ;; esac
done
mapfile -d "" -t sources < "$G/sources.argv"
export LC_ALL=C TZ=UTC SOURCE_DATE_EPOCH=1792454400
cd "$T" || exit 1
total=0
i=0
for s in "${sources[@]}"; do
    o=$out/unit-$(printf %04d $i).o
    t0=${EPOCHREALTIME/./}
    taskset -c 2 "$C" --lanes 1 "${extra[@]}" "${flags[@]}" -c -o "$o" "$s"
    st=$?
    t1=${EPOCHREALTIME/./}
    us=$((t1 - t0))
    total=$((total + us))
    w=full
    readelf -p .comment "$o" 2> /dev/null | grep -q 'buster tape' && w=tape
    printf '%s\t%s\t%s\t%d\t%d\t%s\n' "$mode" "$round" "$s" "$us" "$st" "$w"
    i=$((i + 1))
done
printf '%s\t%s\tTOTAL\t%d\n' "$mode" "$round" "$total"
