#!/bin/bash
# usize.sh DRIVER...: .text of RAD's units, sqlite3.c and the sort
res=$(clang -print-resource-dir); T=$(mktemp -d /dev/shm/us.XXXX); cd /home/user/w/inputs/raddebugger/build
rad=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$res/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
text() { size -A "$1" | awk '$1 ~ /^\.text/ {s+=$2} END {printf "%10d", s}'; }
printf '%-10s %10s %10s %10s %10s %10s %10s %10s\n' driver lnk radbin raddbg server metagen sqlite3 sort
for d in "$@"; do printf '%-10s' $(basename $d); for u in linker/lnk radbin/radbin_main raddbg/raddbg_main raddbg_server/raddbg_server_main metagen/metagen_main; do $d -O2 "${rad[@]}" ../src/$u.c -o $T/x.o 2>/dev/null; text $T/x.o; done; $d -O2 -w -c /home/user/w/inputs/corpus/sqlite/sqlite3.c -o $T/x.o; text $T/x.o; $d -O2 -w -c /home/user/buster/tests/wavefront/opt_bench/inline_sort.c -o $T/x.o; text $T/x.o; echo; done; rm -rf $T
