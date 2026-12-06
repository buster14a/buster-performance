#!/bin/bash
# Profile of the verifier over sqlite3.c's lowered functions (#3449), base compiler.
cd ~/buster-fast-bench/3449-claude-fable || exit 1
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
options="--predefines $corpus/provenance/gnu17-pinned-predefines.txt --no-default-config --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem $corpus/headers/usr/lib/clang/23/include -isystem $corpus/headers/usr/local/include -isystem $corpus/headers/usr/include $corpus/sqlite/sqlite3.c"
{
    ./compiler-base benchmark-ir-source --only verify $options
    perf record -q -e cycles:u -c 150011 -o profile.data ./compiler-base benchmark-ir-source --only verify $options
    perf report -i profile.data --stdio --no-children 2>/dev/null | grep -v "^#" | grep -v "^$" | head -40
    ./compiler-base benchmark-ir --only verify
} > profile.log 2>&1
echo done > profile.status
