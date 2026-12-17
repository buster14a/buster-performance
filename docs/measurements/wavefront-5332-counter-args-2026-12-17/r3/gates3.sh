#!/bin/bash
# #5332 round 3: wf_gates per gate, one grant each. Staged clang (the default) for every gate but self; self with the
# host clang, whose builtin headers are the ones wavefront's driver lists (main's depfile check, #5301).
set -u
D=$HOME/buster-fast-bench/5332-claude/r3
cd "$D"
export EXCLUSIVE_OWNER=claude-5332 EXCLUSIVE_TITLE="Wavefront #5332: wf_gates per gate" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5342
C="--ctest $HOME/buster-fast-bench/4961-fable52/corpora/ctest --lua $HOME/buster-fast-bench/4961-fable52/corpora/lua-src --lua-scripts $HOME/buster-fast-bench/4961-fable52/corpora/lua --rad $HOME/buster-fast-bench/4961-fable52/corpora/rad"
rm -rf $D/tmp_base $D/tmp_head status3
for v in head base; do
  : > $v-gates3.log
  for g in build self tile ctest sqlite lua musl rad san; do
    extra=""; [ $g = self ] && extra="--clang /usr/bin/clang"
    (cd $v && ~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./build/wf_gates --repo $D/$v --tmp $D/tmp_$v --keep-tmp $C $extra --only $g) >> $v-gates3.log 2>&1
    echo "$v $g exit $?" >> status3
  done
done
cd $D/tmp_head && n=0; d=0; for o in $(find . -name "*.o" | sort); do n=$((n+1)); if ! cmp -s "$o" "../tmp_base/$o"; then d=$((d+1)); echo "DIFFERS $o"; fi; done; echo "OBJECTS $d of $n differ" >> $D/status3
echo done >> $D/status3
