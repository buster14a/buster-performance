#!/bin/bash
# #2831 on the 9700X: base (main 3c81242b7) against head (the placement), each step under the lock on its own.
set -u
D=$HOME/buster-fast-bench/2831-claude
X=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=claude-2831
export EXCLUSIVE_TITLE="Tier 1 LICM: moved values placed without the whole-function rewrite (#2831)"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2831
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQ=(--predefines $corpus/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -std=gnu17 -nostdinc -isystem $corpus/headers/usr/lib/clang/23/include -isystem $corpus/headers/usr/local/include -isystem $corpus/headers/usr/include)
cd $D
log() { echo "$(date -u +%FT%TZ) $*" >> $D/status.log; }
step=${1:-all}
if [ "$step" = all ] || [ "$step" = build ]; then
    for t in base head; do
        timeout 2400 $X bash -c "cd $D/$t && BUSTER_HOST_ARCH=znver5 ./build.sh --config Release > $D/build-$t.log 2>&1"
        log "build $t: $?"
        cp $D/$t/build/compiler $D/compiler-$t
    done
fi
if [ "$step" = all ] || [ "$step" = tests ]; then
    for t in base head; do
        timeout 600 $X bash -c "cd $D/$t && taskset -c 2 $D/compiler-$t test-ir-licm > $D/test-ir-licm-$t.txt 2>&1"
        log "test-ir-licm $t: $?"
    done
fi
if [ "$step" = all ] || [ "$step" = objects ]; then
    for cfg in "znver5" "znver5 --tier1-passes=+licm" "x86-64" "znver5 -g"; do
        set -- $cfg
        march=$1; shift
        tag=$(echo "$march $*" | tr ' =+,' '____')
        for t in base head; do
            timeout 600 $X taskset -c 2 $D/compiler-$t "${SQ[@]}" -march=$march --tier1 -O2 --lanes 1 --tier1-report "$@" -c $corpus/sqlite/sqlite3.c -o $D/obj-$tag-$t.o 2> $D/report-$tag-$t.txt
            log "object $tag $t: $?"
        done
        if cmp -s $D/obj-$tag-base.o $D/obj-$tag-head.o; then log "object $tag: identical"; else log "object $tag: DIFFER"; fi
    done
fi
if [ "$step" = all ] || [ "$step" = passes ]; then
    for round in 1 2; do
        for pass in licm hoist; do
            for t in base head; do
                timeout 900 $X taskset -c 2 $D/compiler-$t benchmark-ir-source --passes --only $pass --no-default-config "${SQ[@]}" -march=znver5 $corpus/sqlite/sqlite3.c > $D/passes-$pass-$t-$round.txt 2>&1
                log "passes $pass $t $round: $?"
            done
        done
    done
fi
if [ "$step" = all ] || [ "$step" = compile ]; then
    for cfg in "znver5" "znver5 --tier1-passes=+licm" "x86-64"; do
        set -- $cfg
        march=$1; shift
        tag=$(echo "$march $*" | tr ' =+,' '____')
        for round in $(seq 1 11); do
            # One lock hold per pair, the pair's order alternating.
            if [ $((round % 2)) -eq 1 ]; then order="base head"; else order="head base"; fi
            cmd=""
            for t in $order; do
                cmd="$cmd taskset -c 2 perf stat -x, -e instructions:u,cycles:u -o $D/stat-$tag-$t-$round.csv $D/compiler-$t ${SQ[*]} -march=$march --tier1 -O2 --lanes 1 $* -c $corpus/sqlite/sqlite3.c -o $D/stat-$t.o;"
            done
            timeout 600 $X bash -c "$cmd"
            log "compile $tag $round: $?"
        done
    done
fi
log "done $step"
