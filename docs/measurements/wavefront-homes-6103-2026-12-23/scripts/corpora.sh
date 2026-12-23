#!/bin/bash
# corpora.sh OUT BASE HEAD: wf_opt_b1_test on Lua, raddbg_main.c and musl at four placements, the arms in turn: user cycles in one pass, kernel cycles in another
W=$(cd "$(dirname "$0")" && pwd); cd $W || exit 1; o=$1; shift; mkdir -p raw/$o; C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; I=$HOME/buster-fast-bench/spmd-s1/inputs
[ -s lua33.list ] || ls $I/lua/src/*.c | grep -v '/luac\.c$' > lua33.list
LU=(--batch $W/lua33.list -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
RA=(--file $I/raddebugger/src/raddbg/raddbg_main.c --unity-lazy -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -I$I/raddebugger/src -I$I/raddebugger/build -I/usr/include/freetype2)
MU=(--batch $W/musl1336.list -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
E1="cycles:u,instructions:u,branches:u,branch-misses:u"; E2="cycles:k,L1-icache-load-misses:u,op_cache_hit_miss.op_cache_miss:u"
{ date -u +%FT%TZ; cat /proc/loadavg; uname -r; sha256sum bin/b1-$1-* bin/b1-$2-*; } > raw/$o/env.txt
run() { local c=$1 a=$2 pad=$3 mode=$4 pass=$5 ev=$6; shift 6; local m; case $mode in fe_only) m=(--fe-only);; skip_fin) m=(--skip-finalize --no-verify);; full) m=(--no-verify);; esac
  taskset -c 2 perf stat -j -r 3 -e "$ev" -o raw/$o/${c}_${a}_${mode}_p${pad}_pass$pass.json -- bin/b1-$a-$pad "$@" "${m[@]}" > raw/$o/${c}_${a}_$mode.log 2>&1; }
for pad in 0 528 1056 1584; do case $pad in 0|1056) L=("$1" "$2");; *) L=("$2" "$1");; esac
  for mode in fe_only skip_fin full; do for pass in 1 2; do ev=$E1; [ $pass = 2 ] && ev=$E2
    for a in "${L[@]}"; do run lua $a $pad $mode $pass "$ev" "${LU[@]}"; run raddbg $a $pad $mode $pass "$ev" "${RA[@]}"; run musl $a $pad $mode $pass "$ev" "${MU[@]}"; done; done; done; done
cat /proc/loadavg >> raw/$o/env.txt
