#!/bin/bash
# THROWAWAY (#2831): the counting variants of base and head, built and run under the lock.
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
for t in base head; do
    if [ ! -d $t-count ]; then
        git clone -q --shared $D/base $t-count && (cd $t-count && git checkout -q 3c81242b768e3f2a17ae180aee1c2600aff2b26b)
        if [ $t = head ]; then (cd $t-count && git apply ../head.patch); fi
        python3 $D/count2831.py $D/$t-count >> $D/count-patch.log 2>&1
    fi
    timeout 2400 $X bash -c "cd $D/$t-count && BUSTER_HOST_ARCH=znver5 ./build.sh --config Release > $D/build-$t-count.log 2>&1"
    log "build $t-count: $?"
    cp $D/$t-count/build/compiler $D/compiler-$t-count
done
for cfg in "default" "calls" "licm"; do
    for t in base head; do
        case $cfg in
            default) extra=(); envs=(LICM2831=1) ;;
            calls) extra=(); envs=(LICM2831=1 LICM2831_CALLS=1) ;;
            licm) extra=(--tier1-passes=+licm); envs=(LICM2831=1) ;;
        esac
        timeout 600 $X env "${envs[@]}" taskset -c 2 $D/compiler-$t-count "${SQ[@]}" -march=znver5 --tier1 -O2 --lanes 1 "${extra[@]}" -c $corpus/sqlite/sqlite3.c -o $D/count-$cfg-$t.o 2> $D/count-$cfg-$t.txt
        log "count $cfg $t: $?"
    done
    if cmp -s $D/count-$cfg-base.o $D/count-$cfg-head.o; then log "count $cfg objects: identical"; else log "count $cfg objects: DIFFER"; fi
done
log "done count"
