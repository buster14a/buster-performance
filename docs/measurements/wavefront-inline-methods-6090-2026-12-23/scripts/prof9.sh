#!/bin/bash
# prof9.sh ROUNDS CORPUS ARM...: samples each ARM's compile of CORPUS every 150,011 user cycles on CPU 2, and counts them by symbol.
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); rounds=$1; corpus=$2; shift 2; W=/dev/shm/6090p; mkdir -p "$W" "$D/out9"
rad=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"'
     -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../system/freetype2 -I../../system/libpng16
     -isystem ../../clang -isystem ../../system/x86_64-linux-gnu -isystem ../../system)
case $corpus in lnk) s=../src/linker/lnk.c;; radbin) s=../src/radbin/radbin_main.c;; raddbg) s=../src/raddbg/raddbg_main.c;; esac
for a in "$@"; do cp "$D/bin9/$a" "$W/$a" && chmod +x "$W/$a"; done
cd "$D/../k/inputs/raddebugger/build" || cd "$D/inputs/raddebugger/build" || exit 1
for ((r = 0; r < rounds; r += 1)); do for a in "$@"; do
    taskset -c 2 perf record -q -e cycles:u -c 150011 -o "$W/$a.$r" "$W/$a" -O2 "${rad[@]}" $s -o "$W/x.o" > "$W/log" 2>&1 || { echo "FAIL $a $r"; tail -2 "$W/log"; }
done; done
for a in "$@"; do for ((r = 0; r < rounds; r += 1)); do perf script -i "$W/$a.$r" -F ip,sym 2> /dev/null | awk '{print $2}'; done | sort | uniq -c | sort -rn > "$D/out9/$corpus.$a.txt"; done
rm -rf "$W"
