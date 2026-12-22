#!/usr/bin/env bash
# run1.sh COMMIT UNIT
set -euo pipefail
B=$(cd "$(dirname "$0")" && pwd); c=$1; u=$2; R=$(clang -print-resource-dir)
O=/dev/shm/bis; mkdir -p $O; cd $B/inputs/raddebugger/build
RAD=(-c -w -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem $R/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
case $u in raddbg) f=../src/raddbg/raddbg_main.c;; radbin) f=../src/radbin/radbin_main.c;; lnk) f=../src/linker/lnk.c;; esac
rm -f $O/$c-$u.o
env -i PATH=/usr/bin HOME=/root setarch x86_64 -R $B/dl/sde/pinkit/pin -t $B/tool/obj-intel64/icount.so -o $B/out/$c.$u.tsv -- $B/bin/$c "${RAD[@]}" $f -o $O/$c-$u.o
stat -c %s $O/$c-$u.o; rm -f $O/$c-$u.o
