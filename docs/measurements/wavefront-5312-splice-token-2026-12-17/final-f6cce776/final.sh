#!/bin/bash
# The PR's final commit on main 0cbcdf35: objects, wf_gates, LEX counters and sqlite3.c pairs. One hold per run.
set -u
D=~/buster-fast-bench/5312-claude/final
B=$D/bin
P=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
K=~/buster-fast-bench/4961-fable52/corpora
export EXCLUSIVE_OWNER=claude-5312 EXCLUSIVE_TITLE="Wavefront #5312: join splices inside tokens" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5360
X=~/buster-fast-bench/exclusive.sh
cd $D
echo "base $(cat bin/BASE.txt) head $(cat bin/HEAD.txt)"
sha256sum $B/buster-wf* $B/cc-*
rm -rf repo && git clone -q https://github.com/buster14a/buster repo && (cd repo && git checkout -q "$(cat ../bin/BASE.txt)" && git -c user.name=agent -c user.email=agent@localhost am -q ../bin/final.patch) || { echo "PATCH DOES NOT APPLY"; exit 1; }
(cd repo && git log --oneline -2)
# objects
sed "s#^D=.*#D=$D#; s#\$B/buster-wf-cc-head2 #\$B/buster-wf-cc-head #g; s#O=/tmp/5312-claude-objcmp#O=/tmp/5312-claude-objcmp-final#" ../objcmp.sh > objcmp.sh
chmod +x objcmp.sh
$X timeout -k 5 900 ./objcmp.sh > objcmp.log 2>&1
grep "== " objcmp.log | tail -1
# gates
for g in self tile ctest sqlite lua musl rad san; do
  echo "== gate $g $(date -u)"
  $X timeout -k 5 900 ../wf_gates --only $g --repo $D/repo --tmp /tmp/5312-claude-final-$g --ctest $K/ctest --lua $K/lua-src --lua-scripts $K/lua --rad $K/rad > gate-$g.log 2>&1
  echo "rc=$?"
  grep -E "^==> GATE \[$g\]|^  \[$g\]|FAIL" gate-$g.log | tail -6
  rm -rf /tmp/5312-claude-final-$g
done
# counters
RADF="-w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system"
cd $K/rad/raddebugger/build
for r in 1 2; do
  for v in base head; do
    echo "== sqlite3.c $v"
    $X timeout -k 5 120 taskset -c 2 $B/buster-wf-$v --perf-stages 5 $P/sqlite/sqlite3.c /dev/shm/5312-f.o -w -I$P/sqlite 2>&1 | grep -E "uninstr|^(LEX|INTERN) " | head -3
    echo "== raddbg_main.c $v"
    eval $X timeout -k 5 120 taskset -c 2 $B/buster-wf-$v --perf-stages 3 ../src/raddbg/raddbg_main.c /dev/shm/5312-f.o $RADF 2>&1 | grep -E "uninstr|^(LEX|INTERN) " | head -3
  done
done
for pad in 64 1040 2112; do
  echo "== pair sqlite3.c pad $pad"
  $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 31 --bytes 9507037 --pair -- base $B/cc-base-p$pad -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o /dev/shm/5312-a.o ::: head $B/cc-head-p$pad -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o /dev/shm/5312-b.o 2>&1 | grep -E "after itself|^pair"
done
rm -f /dev/shm/5312-f.o /dev/shm/5312-a.o /dev/shm/5312-b.o
echo "== final done $(date -u)"
