#!/bin/bash
# lookbench.sh: the name lookup's cost on the 9700X (lookbench.c), on CPU 2, three times
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
"$clang" -O3 -g -march=znver5 -I"$W" -fwrapv -funsigned-char -fno-strict-aliasing -w lookbench.c -o lookbench || exit 1
for i in 1 2 3; do taskset -c 2 ./lookbench names.txt /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c; done
