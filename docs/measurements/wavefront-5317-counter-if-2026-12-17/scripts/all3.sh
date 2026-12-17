#!/usr/bin/env bash
# Against the new merge base: main c07003779 (base) and the merged head 0a81f20d (new); builds, wf_gates, objects, pairs, counters.
set -u
DIR=~/buster-fast-bench/5331-claude
cd "$DIR"; mkdir -p res3; S=res3/status
(cd base && git fetch -q origin main && git checkout -q c07003779a302241f9c9fcbe91c4a0f2a1d65919)
(cd new && git fetch -q origin claude/wf-counter-if-5331 && git checkout -q 0a81f20d597928d17143616eb4e0f0e7584f67ca)
rm -rf bin_base bin_new
scripts/lock.sh scripts/build_one.sh base > res3/build_base.log 2>&1; echo "build base $?" >> $S
scripts/lock.sh scripts/build_one.sh new > res3/build_new.log 2>&1; echo "build new $?" >> $S
C="--ctest $HOME/buster-fast-bench/4961-fable52/corpora/ctest --lua $HOME/buster-fast-bench/4961-fable52/corpora/lua-src --lua-scripts $HOME/buster-fast-bench/4961-fable52/corpora/lua --rad $HOME/buster-fast-bench/4961-fable52/corpora/rad"
(cd new && clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o build/wf_gates && ../scripts/lock.sh timeout -k 5 1500 ./build/wf_gates --repo $DIR/new --tmp $DIR/tmp_g3 $C) > res3/gates_0a81f20d.log 2>&1; echo "gates $?" >> $S
rm -rf "$DIR/tmp_g3"
scripts/lock.sh timeout -k 5 300 scripts/objs.sh > res3/objs.log 2>&1; echo "objs $?" >> $S
for c in sqlite raddbg lua musl; do
  case $c in sqlite) r=41;; raddbg) r=25;; lua) r=41;; musl) r=25;; esac
  for pad in 0 1040 2096; do
    scripts/lock.sh timeout -k 5 500 scripts/pair.sh $c $pad $r > res3/pair_${c}_p${pad}.log 2>&1; echo "pair $c $pad $?" >> $S
    mv res/raw_${c}_p${pad}.txt res3/ 2>/dev/null
  done
  scripts/lock.sh timeout -k 5 300 scripts/ucount.sh $c > res3/ucount_$c.log 2>&1; echo "ucount $c $?" >> $S
done
for c in sqlite raddbg; do
  scripts/lock.sh timeout -k 5 300 scripts/stages.sh $c > res3/stages_$c.log 2>&1; echo "stages $c $?" >> $S
done
echo done >> $S
