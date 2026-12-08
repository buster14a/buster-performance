#!/usr/bin/env bash
# bisect.sh: G2's instructions with each group of #4249's hooks taken out of head (b3d4e06e), one at a time, in a
# worktree of its own (var): v1 the expression engine's (c_tape_expr.c as main's), v2 the statement-level ones
# (c_tape_cc.c), v3 the refill's shift (c_tape_types.c). Each build and each count is its own hold of the lock.
set -uo pipefail
D=~/buster-fast-bench/4249-claude
C=~/buster-fast-bench/1340-codex-20261124/corpus
export EXCLUSIVE_OWNER=4249-claude EXCLUSIVE_TITLE="buster#4249: G2 bisection of the hooks" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4565
A=(--predefines $C/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
   -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include
   -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I $C/sqlite -c $C/sqlite/sqlite3.c)
count() { # NAME BINARY: 5 counts
  for i in 1 2 3 4 5; do
    perf stat -x, -e instructions:u -o $D/obj/bperf.txt -- taskset -c 2 $2 "${A[@]}" -o $D/obj/b.o > /dev/null 2>&1
    printf '%s\t%s\n' "$1" "$(awk -F, '$3~/^instructions/{print $1}' $D/obj/bperf.txt)" >> $D/bisect.tsv
  done
}
cd $D
[ -d var ] || git -C head worktree add -q ../var HEAD
mkdir -p variants && tar xzf variants.tgz -C variants
build() { (cd $D/var && BUSTER_DEBUG_INFO=0 ~/buster-fast-bench/exclusive.sh timeout -k 15 1200 ./build.sh --config Release) > $D/bisect-build-$1.log 2>&1; echo "$1 build rc=$?" >> $D/bisect.status; }
rm -f $D/bisect.tsv
for v in v1 v2 v3; do
  f=$(ls variants/$v)
  git -C var checkout -q -- .
  cp variants/$v/$f var/src/buster/compiler/$f
  build $v
  cp var/build/compiler bin-$v
  ~/buster-fast-bench/exclusive.sh bash -c "$(declare -p A D); $(declare -f count); count base $D/bin-base; count head $D/bin-head; count $v $D/bin-$v" >> $D/bisect.status 2>&1
done
git -C var checkout -q -- .
echo done >> $D/bisect.status
