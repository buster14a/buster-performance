#!/usr/bin/env bash
# setup.sh: the clone at main and the PRs' heads, the four builds (main, main+#4037, main+#4038, main+both) each
# linked at eight placements of c_tape.c's code, the census build, the inputs and the unit lists.
set -uo pipefail
cd ~/buster-fast-bench/4037-claude-nbbocz
export EXCLUSIVE_OWNER=claude-nbbocz EXCLUSIVE_TITLE="more measurements for #4037 and #4038" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4037
W=$PWD
MAIN=8ebde6365bbff4d62e38be1996b6e87b2ec5bd7d
P37=4cb5edcb6786c5e1fe9b1f4abf72a97bb1a4a017
P38=0bba3d4f4f856cd9f3e79e72d36310158791a49e
g() { git -c user.name=measure -c user.email=measure@benchpress "$@"; }
if [ ! -d repo ]; then git clone -q --reference ../tape-claude-ky3spc/repo --dissociate https://github.com/buster14a/buster.git repo || exit 1; fi
cd repo
git fetch -q origin main codex/tape-header-macros codex/tape-startup || exit 1
g checkout -q -B base $MAIN
g checkout -q -B p37 $MAIN && g merge -q --no-edit $P37 || exit 1
g checkout -q -B p38 $MAIN && g merge -q --no-edit $P38 || exit 1
g checkout -q -B both $MAIN && g merge -q --no-edit $P37 && g merge -q --no-edit $P38 || exit 1
for b in base p37 p38 both; do echo "$b $(git rev-parse $b) tree $(git rev-parse $b^{tree})"; done > $W/commits.txt
cd $W
# Inputs: copies of the RAD Debugger kit and Lua 5.4.8 the #3743 sweeps used; SQLite and musl from the frozen corpus.
[ -d raddebugger-tape-5b0d5f6 ] || cp -a ../tape-claude-ky3spc/raddebugger-tape-5b0d5f6 .
[ -d lua-5.4.8 ] || cp -a ../tape-claude-ky3spc/lua-5.4.8 .
printf 'int sum(int a,int b){return a+b;}\n' > sum.c
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
O=/dev/shm/c4037-measure.o
source raddebugger-tape-5b0d5f6/options.sh
tabs() { local IFS=$'\t'; echo "$*"; }
: > list-rad.txt
for u in "${rad_units[@]}"; do tabs $W/raddebugger-tape-5b0d5f6/raddebugger/build "${rad_flags[@]}" ../src/$u.c -o $O >> list-rad.txt; done
tabs $CORP/sqlite --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c -o $O > list-sqlite.txt
lua=(--tape -c --predefines $CORP/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem $CORP/headers/usr/lib/clang/23/include -isystem $CORP/headers/usr/local/include -isystem $CORP/headers/usr/include -DLUA_USE_JUMPTABLE=1)
: > list-lua.txt
for f in $W/lua-5.4.8/src/*.c; do tabs $W/lua-5.4.8/src "${lua[@]}" $f -o $O >> list-lua.txt; done
musl=(--tape -c --predefines provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I libc/musl/arch/x86_64 -I libc/musl/arch/generic -I musl-generated/obj/src/internal -I libc/musl/src/include -I libc/musl/src/internal -I musl-generated/obj/include -I libc/musl/include)
: > list-string.txt
for f in $CORP/libc/musl/src/string/*.c; do tabs $CORP "${musl[@]}" $f -o $O >> list-string.txt; done
tabs $W --tape -c sum.c -o $O > list-sum.txt
wc -l list-*.txt
[ -x runset ] || ~/buster-fast-bench/exclusive.sh cc -O2 -o runset runset2.c || exit 1
# The four builds, one tree in turn (incremental), each a hold of the lock: Release, znver5, no debug information.
cd repo
for b in base p37 p38 both; do
  git checkout -q $b
  ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh shifts --config Release $W/shifts-$b c_tape.c 0 528 1056 1584 2112 2640 3168 3696 > $W/build-$b.log 2>&1
  echo "build $b exit $?"
  sha256sum $W/shifts-$b/compiler-* >> $W/binaries.txt
done
# The census build: both PRs and census.patch, in a worktree of its own.
[ -d $W/census ] || git worktree add -q --detach $W/census both
cd $W/census && git checkout -q -- . && git apply $W/census.patch || { echo "census apply failed"; exit 1; }
~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release > $W/build-census.log 2>&1
echo "build census exit $?"
echo done
