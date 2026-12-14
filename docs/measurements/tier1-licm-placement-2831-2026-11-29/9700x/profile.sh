#!/bin/bash
# THROWAWAY (#2831): where +licm's whole-compile saving falls outside the LICM calls: one sampled profile per build.
set -u
D=$HOME/buster-fast-bench/2831-claude
X=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=claude-2831
export EXCLUSIVE_TITLE="Tier 1 LICM: moved values placed without the whole-function rewrite (#2831)"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2831
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQ="--predefines $corpus/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -std=gnu17 -nostdinc -isystem $corpus/headers/usr/lib/clang/23/include -isystem $corpus/headers/usr/local/include -isystem $corpus/headers/usr/include"
for t in base head; do
    timeout 600 $X bash -c "taskset -c 2 perf record -q -e instructions:u -c 200003 -o $D/perf-licm-$t.data $D/compiler-$t $SQ -march=znver5 --tier1 -O2 --lanes 1 --tier1-passes=+licm -c $corpus/sqlite/sqlite3.c -o $D/perf-$t.o"
    echo "$(date -u +%FT%TZ) profile $t: $?" >> $D/status.log
    perf report -q -i $D/perf-licm-$t.data --no-children --sort sym --stdio 2>/dev/null | head -60 > $D/perf-licm-$t.txt
done
echo "$(date -u +%FT%TZ) done profile" >> $D/status.log
