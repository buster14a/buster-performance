#!/usr/bin/env bash
# Unit prices on CPU 2 (run under the lock).
set -euo pipefail
W=$HOME/buster-fast-bench/5673-claude
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
mkdir -p /dev/shm/5673/kp "$W/res/kprice"
cat "$CORP/sqlite/sqlite3.c" "$CORP/libc/musl/include/stdio.h" > /dev/null
taskset -c 2 "$W/bin/kprice" /dev/shm/5673/kp "$CORP/libc/musl/include/stdio.h" "$CORP/sqlite/sqlite3.c" /usr/include > "$W/res/kprice/run$1.tsv"
rm -rf /dev/shm/5673/kp
