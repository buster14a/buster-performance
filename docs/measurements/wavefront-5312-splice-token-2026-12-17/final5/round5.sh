#!/bin/bash
# PR #5360 head 95b26213 on main a00a9e09 (wf_lex_tile back in its 0x340 slot): objects, wf_gates, LEX counters,
# and wf_bench pairs on sqlite3.c, raddbg_main.c, Lua and musl at three pads. One hold per run.
set -u
D=~/buster-fast-bench/5312-claude/final5
B=$D/bin
P=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
K=~/buster-fast-bench/4961-fable52/corpora
export EXCLUSIVE_OWNER=claude-5312 EXCLUSIVE_TITLE="Wavefront #5312: join splices inside tokens" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5360
X=~/buster-fast-bench/exclusive.sh
cd $D
chmod +x $B/*
$B/buster-wf-cc-head --version > /dev/null 2>&1; echo "head --version rc=$?"
echo "base $(cat bin/BASE.txt) head $(cat bin/HEAD.txt)"
sha256sum $B/buster-wf* $B/cc-*
rm -rf repo && git clone -q https://github.com/buster14a/buster repo && (cd repo && git checkout -q "$(cat ../bin/BASE.txt)" && git -c user.name=agent -c user.email=agent@localhost am -q ../bin/final.patch) || { echo "PATCH DOES NOT APPLY"; exit 1; }
(cd repo && git log --oneline -2)
sed "s#^D=.*#D=$D#; s#O=/tmp/5312-claude-objcmp-final#O=/tmp/5312-claude-objcmp-final5#" ../final/objcmp.sh > objcmp.sh
chmod +x objcmp.sh
$X timeout -k 5 900 ./objcmp.sh > objcmp.log 2>&1
grep "== " objcmp.log | tail -1
$X timeout -k 5 300 clang -O2 -Wall -Wextra -Werror repo/tools/wavefront/wf_gates.c -o $D/wf_gates || exit 1
for g in self tile ctest sqlite lua musl rad san; do
  echo "== gate $g $(date -u)"
  $X timeout -k 5 900 $D/wf_gates --only $g --repo $D/repo --tmp /tmp/5312-claude-final5-$g --ctest $K/ctest --lua $K/lua-src --lua-scripts $K/lua --rad $K/rad > gate-$g.log 2>&1
  echo "rc=$?"
  grep -E "^==> GATE \[$g\]|^  \[$g\]|FAIL" gate-$g.log | tail -6
  rm -rf /tmp/5312-claude-final5-$g
done
RADF="-w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system"
cd $K/rad/raddebugger/build
for r in 1 2; do
  for v in base head; do
    echo "== sqlite3.c $v"
    $X timeout -k 5 120 taskset -c 2 $B/buster-wf-$v --perf-stages 5 $P/sqlite/sqlite3.c /dev/shm/5312-f.o -w -I$P/sqlite 2>&1 | grep -E "uninstr|^(LEX|INTERN|PP) " | head -4
    echo "== raddbg_main.c $v"
    eval $X timeout -k 5 120 taskset -c 2 $B/buster-wf-$v --perf-stages 3 ../src/raddbg/raddbg_main.c /dev/shm/5312-f.o $RADF 2>&1 | grep -E "uninstr|^(LEX|INTERN|PP) " | head -4
  done
done
M=$P/libc/musl
MI="-I$M/arch/x86_64 -I$M/arch/generic -I$P/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$P/musl-generated/obj/include -I$M/include"
LUA=$(ls $K/lua-src/*.c | grep -v '/luac.c$' | sort)
mkdir -p /dev/shm/5312-lua /dev/shm/5312-musl
for pad in 64 1040 2112; do
  echo "== pair sqlite3.c pad $pad"
  $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 41 --bytes 9507037 --pair -- base $B/cc-base-p$pad -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o /dev/shm/5312-a.o ::: head $B/cc-head-p$pad -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o /dev/shm/5312-b.o 2>&1 | grep -E "after itself|^pair"
  echo "== pair raddbg_main.c pad $pad"
  eval $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 21 --pair -- base $B/cc-base-p$pad -c $RADF ../src/raddbg/raddbg_main.c -o /dev/shm/5312-a.o ::: head $B/cc-head-p$pad -c $RADF ../src/raddbg/raddbg_main.c -o /dev/shm/5312-b.o 2>&1 | grep -E "after itself|^pair"
  echo "== pair Lua 33-unit batch pad $pad"
  (cd /dev/shm/5312-lua && $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 31 --pair -- base $B/cc-base-p$pad -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $LUA ::: head $B/cc-head-p$pad -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $LUA 2>&1 | grep -E "after itself|^pair")
  echo "== pair musl batch pad $pad"
  (cd /dev/shm/5312-musl && $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 15 --pair -- base $B/cc-base-p$pad -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $MI -c $(cat $D/../musl.list) ::: head $B/cc-head-p$pad -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $MI -c $(cat $D/../musl.list) 2>&1 | grep -E "after itself|^pair")
done
rm -rf /dev/shm/5312-lua /dev/shm/5312-musl /dev/shm/5312-f.o /dev/shm/5312-a.o /dev/shm/5312-b.o
echo "== round5 done $(date -u)"
