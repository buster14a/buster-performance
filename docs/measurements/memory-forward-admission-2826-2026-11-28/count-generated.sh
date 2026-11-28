#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/programs"
root=$PWD
corpus=/tmp/buster-2553-cloud
export LC_ALL=C DEBUGINFOD_URLS= VALGRIND_LIB=$corpus/valgrind/usr/libexec/valgrind
mkdir -p bin counts
for name in speedtest1 calls tables strings closures arithmetic; do
 app=lua
 args=("/tmp/buster-2826-inputs/scripts/$name.lua")
 if [[ $name == speedtest1 ]]; then app=speedtest1; args=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 "$root/count.db"); fi
 for side in full-off full selective; do
     key=$side-$name
     cp "$side-default/$app" "bin/$app"
     "$corpus/valgrind/usr/bin/valgrind" --tool=callgrind --callgrind-out-file="counts/$key.cg" "$root/bin/$app" "${args[@]}" > "counts/$key.out" 2> "counts/$key.log"
     if [[ $app == lua ]]; then cmp "counts/$key.out" "$corpus/ref/$name-clang0.out"; fi
     grep '^summary:' "counts/$key.cg" > "counts/$key.summary"
     gzip -1f "counts/$key.cg"
 done
done
