#!/bin/bash
# hrun.sh NAME OUT [harness arguments]: bin/direct-NAME on the corpus's sqlite3.c with the 9700X job's options.
S=/tmp/claude-0/-home-user-buster/c3779bd0-4a85-5c44-874e-02cc20f95b86/scratchpad
C=/home/user/corpus
n=$1; out=$2; shift 2
FEATURES=/home/user/buster-performance/docs/measurements/direct-redesign-2850-2026-11-28/scripts/features.txt exec $S/bin/direct-$n --predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c -o $out "$@"
