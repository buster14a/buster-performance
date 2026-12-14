#!/bin/bash
# s2.sh STAGE1 OUT TREE: a stage 2 for #3817's vector fills: TREE's bootstrap units (g1-p17's sources and Release flags
# less -O3/-Wall/-Werror) compiled by STAGE1 one at a time as g1.sh's tape mode does, pinned to CPU 2, then linked as
# tools/ci/selfhost.c links. Prints the units, those the tape path wrote, and the link's status.
set -u
G=$HOME/buster-fast-bench/4252-claude/g1-p17
stage1=$1
# EXTRA: more options for every compile (--no-tape: the full pipeline's Tier 0).
read -r -a extra <<< "${EXTRA:-}"
out=$2
tree=$3
rm -rf "$out" && mkdir -p "$out"
mapfile -d "" -t all < "$G/flags.argv"
flags=()
for f in "${all[@]}"; do
    case "$f" in -O3 | -Wall | -Werror) ;; *) flags+=("$f") ;; esac
done
mapfile -d "" -t sources < "$G/sources.argv"
export LC_ALL=C TZ=UTC SOURCE_DATE_EPOCH=1792454400
cd "$tree" || exit 1
objects=()
tape=0
i=0
for s in "${sources[@]}"; do
    o=$out/unit-$(printf %04d $i).o
    taskset -c 2 "$stage1" --lanes 1 "${extra[@]}" "${flags[@]}" -c -o "$o" "$s" > "$out/unit-$i.log" 2>&1 || echo "unit $s failed"
    if readelf -p .comment "$o" 2>/dev/null | grep -q 'buster tape'; then
        tape=$((tape + 1))
    fi
    objects+=("$o")
    i=$((i + 1))
done
clang -no-pie "${objects[@]}" -lm -ldl -lpthread -o "$out/compiler"
echo "units $i tape $tape link $?"
