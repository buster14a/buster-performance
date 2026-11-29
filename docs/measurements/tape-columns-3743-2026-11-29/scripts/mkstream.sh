#!/bin/bash
# mkstream.sh: sqlite3.c preprocessed by the staged clang with the 9700X job's options (the corpus's headers and
# pinned predefines), as the generator's own harness takes it: sqlite3.i beside this script.
set -euo pipefail
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
"$clang" -E -P -w -undef -nostdinc -std=gnu17 -include $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include \
  -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c -o "$W/sqlite3.i"
ls -la "$W/sqlite3.i"; sha256sum "$W/sqlite3.i"
