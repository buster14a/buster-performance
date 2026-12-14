#!/bin/bash
# G1 again, each path writing files of its own. In measure.sh's G1 both lists wrote the same .s paths, so each -S of
# one path overwrote the other's text, and on this host's btrfs (compress=zstd:3) shrinking a file (object_write_file's
# ftruncate, where the old text is longer) writes back and waits for its tail: the tape path's Lua -S took 150 ms a
# round there and 55 ms in the -c against -S run, where it overwrote its own text. Here the full pipeline's outputs are
# NAME.full.s; each corpus is one run under the lock, as in measure.sh. Then each path's texts' sizes.
D=$(cd "$(dirname "$0")" && pwd)
export EXCLUSIVE_OWNER=claude-3817-S-wvj0l3 EXCLUSIVE_TITLE="tape -S of one C file (#3817 step 2)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4255
X=~/buster-fast-bench/exclusive.sh
compiler=$D/branch/build/compiler
until grep -q '^chain-done' "$D/chain.log"; do sleep 10; done
cd "$D/work"
for corpus in empty sqlite lua musl; do
  sed 's/\.s$/.full.s/' "$D/lists/$corpus.B" > "$D/lists/$corpus.B2"
done
for corpus in empty sqlite lua musl; do
  case $corpus in musl) rounds=5 ;; *) rounds=11 ;; esac
  $X taskset -c 2 "$D/abrun" "$compiler" $rounds "$D/lists/$corpus.A" "$D/lists/$corpus.B2" > "$D/results/g1b-$corpus.txt" 2> "$D/results/g1b-$corpus.err"
  echo "g1b $corpus $?"
done
for corpus in empty sqlite lua musl; do
  tape=$(find "$D/work/$corpus" -name '*.s' ! -name '*.full.s' -printf '%s\n' | awk '{s += $1; n += 1} END {print n, s}')
  full=$(find "$D/work/$corpus" -name '*.full.s' -printf '%s\n' | awk '{s += $1; n += 1} END {print n, s}')
  smaller=0
  for f in "$D/work/$corpus"/*.full.s; do
    t=${f%.full.s}.s
    [ -f "$t" ] && [ "$(stat -c %s "$t")" -lt "$(stat -c %s "$f")" ] && smaller=$((smaller + 1))
  done
  echo "sizes $corpus tape(files bytes) $tape full(files bytes) $full tape-smaller $smaller"
done > "$D/results/sizes.txt"
echo g1b-done
