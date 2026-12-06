#!/bin/bash
# G1 a third time, with every output on tmpfs (/dev/shm): in g1b.sh, each path writing its own files on this host's
# btrfs, Lua's rounds came in two modes that swapped halfway (the tape path's -S 55 ms then 80-90 ms, the full
# pipeline's 171-190 ms then 140 ms), the file system's writeback rather than the compilers. Here the lines are the
# same compiles (lists X.A and X.B2) run in a directory on tmpfs; each corpus one run under the lock.
D=$(cd "$(dirname "$0")" && pwd)
export EXCLUSIVE_OWNER=claude-3817-S-wvj0l3 EXCLUSIVE_TITLE="tape -S of one C file (#3817 step 2)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4255
X=~/buster-fast-bench/exclusive.sh
compiler=$D/branch/build/compiler
M=/dev/shm/claude-3817-S-wvj0l3
until grep -q '^smaps-done' "$D/smaps.log"; do sleep 10; done
for corpus in empty sqlite lua musl; do
  mkdir -p "$M/$corpus"
  awk -v dir="$M/$corpus" 'BEGIN { FS = OFS = "\t" } { $1 = dir; print }' "$D/lists/$corpus.A" > "$D/lists/$corpus.A3"
  awk -v dir="$M/$corpus" 'BEGIN { FS = OFS = "\t" } { $1 = dir; print }' "$D/lists/$corpus.B2" > "$D/lists/$corpus.B3"
done
for corpus in empty sqlite lua musl; do
  case $corpus in musl) rounds=5 ;; *) rounds=11 ;; esac
  $X taskset -c 2 "$D/abrun" "$compiler" $rounds "$D/lists/$corpus.A3" "$D/lists/$corpus.B3" > "$D/results/g1c-$corpus.txt" 2> "$D/results/g1c-$corpus.err"
  echo "g1c $corpus $?"
done
du -sb "$M"/* > "$D/results/g1c-sizes.txt"
rm -rf "$M"
echo g1c-done
