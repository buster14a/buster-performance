#!/bin/bash
# cnt8.sh DIR OUT ROUNDS: one hold: user cycles, instructions and mispredicts of every placement in DIR/base and DIR/head, sqlite3.c, Lua's 33 files, radbin_main.c and lnk.c, buster-wf-opt -O2
export LC_ALL=C; D=$1; O=$2; N=$3; I=$D/wavefront-inputs; W=/dev/shm/6089-cnt8; rm -rf $W; mkdir -p $W; : > $O
SQ=(-O2 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$I/corpus/sqlite $I/corpus/sqlite/sqlite3.c -o $W/sq.o)
LU=(-O2 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c); for f in $I/lua/src/*.c; do case $f in */luac.c) ;; *) LU+=($f);; esac; done
R=(-O2 -c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem /usr/lib/clang/23/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
arms=(); for p in 0 528 1056 1584 2112 2640 3168 3696; do for a in base head; do cp $D/bin8/$a-$p $W/$a-$p; chmod +x $W/$a-$p; arms+=($a-$p); done; done; A=${#arms[@]}
one() { local a; cd $W; case $1 in sq) a=("${SQ[@]}");; lu) a=("${LU[@]}");; rb) cd $I/raddebugger/build; a=("${R[@]}" ../src/radbin/radbin_main.c -o $W/rb.o);; lk) cd $I/raddebugger/build; a=("${R[@]}" ../src/linker/lnk.c -o $W/lk.o);; esac; perf stat -x, -e cycles:u,instructions:u,branch-misses:u -o $W/st taskset -c 2 $W/$2 "${a[@]}" > $W/out 2>&1; local s=$?; echo "$1 $2 $3 $s $(grep -v '^#' $W/st | grep , | cut -d, -f1 | tr '\n' ' ')" >> $O; }
for c in sq lu rb lk; do
  for a in ${arms[@]}; do one $c $a w; done
  for ((r=0;r<N;r++)); do for ((i=0;i<A;i++)); do j=$(( (r % 4 < 2 ? i : A-1-i) )); k=$(( (j + 2*r) % A )); [ $((r % 2)) = 1 ] && k=$((k ^ 1)); one $c ${arms[$k]} $r; done; done
done
rm -rf $W
