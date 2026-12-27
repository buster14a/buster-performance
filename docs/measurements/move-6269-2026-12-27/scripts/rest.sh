#!/bin/bash
S=/tmp/claude-0/s/807251852245/scratchpad; R=$S/e2e/record
export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH
cd /home/user/wt-mod2 || exit 1
while pgrep -f e2e/code.sh > /dev/null; do sleep 5; done
run() { local name=$1; shift; "$@" > $R/$name.report 2> $S/e2e/$name.err; echo "$name: exit $?, $(grep -c ^evidence $R/$name.report) lines, $(date -u +%T)"; }
clang -std=gnu17 -O2 -Isrc src/tests/compiler/cxx/check.c -o build/cxx_check -lm -lpthread && run cxx build/cxx_check --same build/same src/samples/compiler/cxx
clang -O2 -w src/tests/compiler/gates.c -o build/wf_gates -lm -lpthread && run objects build/wf_gates --only build,objcheck --inputs /home/user/wf-inputs --parent-cc build/same/base.out/buster-cc --parent-opt build/same/base.out/buster-opt
build/receipt run $R/move.report move left build/check/restructure check . > $S/e2e/move.err 2>&1; echo "move left: $?"
build/receipt run $R/again.report move again sh -c 'rm -rf build/again && git worktree add -q --detach build/again HEAD && build/check/restructure apply build/again && git -C build/again diff --quiet; r=$?; git worktree remove --force build/again; exit $r' > $S/e2e/again.err 2>&1; echo "move again: $?"
