#!/bin/bash
# smoke.sh: selfhost.c's smoke commands by the tape-built and the full-pipeline-built stage 2, one exclusive hold per
# command, pinned to CPU 2, from the p16 tree; prints stage, command, microseconds, status.
G=$HOME/buster-fast-bench/4252-claude/g1
cd $HOME/buster-fast-bench/4252-claude/p16-tree || exit 1
export LC_ALL=C TZ=UTC SOURCE_DATE_EPOCH=1792454400
for c in test-baked-tables test-lexer test-x86-encoder test-branch-sizing test-dataflow test-link test-types test-refinement test-lanes test-ir test-calling-convention test-diagnostics test-bindings test-x86-semantics; do
    for m in ${MODES:-full tape}; do
        EXCLUSIVE_OWNER=claude-4252 EXCLUSIVE_TITLE="#4252 G1 code half: stage 2 smoke" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4252 \
            $HOME/buster-fast-bench/exclusive.sh bash -c 't0=${EPOCHREALTIME/./}; taskset -c 2 '"$G/stage2-$m $c"' > /dev/null 2>&1; s=$?; t1=${EPOCHREALTIME/./}; printf "%s\t%s\t%d\t%d\n" '"$m $c"' $((t1 - t0)) $s' 2>&1 | grep -v 'exclusive.sh\|title:\|link:'
    done
done
