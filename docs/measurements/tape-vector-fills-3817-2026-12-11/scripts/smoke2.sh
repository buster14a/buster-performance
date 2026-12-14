#!/bin/bash
# smoke2.sh ROUND STAGE2...: selfhost.c's smoke commands by each stage 2, one exclusive hold per command and binary,
# pinned to CPU 2, from the p18 tree; prints round, binary, command, microseconds, status. The binaries alternate in
# each command's turn, their order reversed on even rounds.
round=$1
shift
cd $HOME/buster-fast-bench/4252-claude/g2-55373779e || exit 1
export LC_ALL=C TZ=UTC SOURCE_DATE_EPOCH=1792454400
list=("$@")
if [ $((round % 2)) -eq 0 ]; then
    list=()
    for ((i=$#; i>=1; i--)); do list+=("${!i}"); done
fi
for c in test-baked-tables test-lexer test-x86-encoder test-branch-sizing test-dataflow test-link test-types test-refinement test-lanes test-ir test-calling-convention test-diagnostics test-bindings test-x86-semantics; do
    for b in "${list[@]}"; do
        EXCLUSIVE_OWNER=claude-4252 EXCLUSIVE_TITLE="#3817 vector fills: stage 2 smoke" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3817 \
            $HOME/buster-fast-bench/exclusive.sh bash -c 't0=${EPOCHREALTIME/./}; taskset -c 2 '"$b $c"' > /dev/null 2>&1; s=$?; t1=${EPOCHREALTIME/./}; printf "%s\t%s\t%s\t%d\t%d\n" '"$round $b $c"' $((t1 - t0)) $s' 2>&1 | grep -v 'exclusive.sh\|title:\|link:'
    done
done
