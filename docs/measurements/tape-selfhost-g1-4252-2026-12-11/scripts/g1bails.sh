#!/bin/bash
# g1bails.sh: the tape path's leave reasons for the bootstrap's units on this host (BUSTER_TEST_TAPE_BAILS).
set -u
T=$HOME/buster-fast-bench/4252-claude/p15-tree
G=$HOME/buster-fast-bench/4252-claude/g1
mapfile -d "" -t all < "$G/flags.argv"
flags=()
for f in "${all[@]}"; do
    case "$f" in -O3 | -Wall | -Werror) ;; *) flags+=("$f") ;; esac
done
mapfile -d "" -t sources < "$G/sources.argv"
export LC_ALL=C TZ=UTC SOURCE_DATE_EPOCH=1792454400
cd "$T" || exit 1
out=/dev/shm/claude-4252-g1/bails
rm -rf "$out" && mkdir -p "$out"
for s in "${sources[@]}"; do
    b=$out/$(basename "$s").bail
    BUSTER_TEST_TAPE_BAILS=$b taskset -c 2 "$G/compiler" --lanes 1 "${flags[@]}" -c -o "$out/$(basename "$s").o" "$s" > /dev/null 2>&1
    [ -s "$b" ] && printf '%s\t%s\n' "$(basename "$s")" "$(head -c 300 "$b" | tr '\n' ' ')"
done
