#!/bin/bash
# build.sh W: objects and programs of every arm, with 0 and 16 bytes in front of the code
#   b: buster-wf-opt -O2 of the preprocessed units; s: the same with the constants in the parameters' places
#   c: clang -O2's own pipeline; n: without ipsccp and called-value-propagation; d: without deadargelim as well
#   k: the checking build (clang -O1), which traps where a fact is false
# WHAT: wf, clang and link, or all three
W=$1; what=${2:-wf clang link}; R=$W/rt; I=$W/inputs; O=$R/obj; mkdir -p $O $R/prog; cd $R
wf=$W/bin/wf-opt-roomy
sq=(-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$I/corpus/sqlite)
lua=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX '-Dluai_makeseed(L)=0x5eedu')
if [[ $what = *wf* ]]; then
for u in lnk radbin sqlite3; do
    $wf -O2 -w -mcx16 -c $u.i -o $O/$u.b.o || echo "FAIL $u b" &
    $wf -O2 -w -mcx16 -c $u.subst.i -o $O/$u.s.o || echo "FAIL $u s" &
    clang -O1 -w -mcx16 -c $u.check.i -o $O/$u.k.o || echo "FAIL $u k" &
    wait
done
fi; if [[ $what = *clang* ]]; then
for u in lnk radbin sqlite3; do for a in all:c none:n nodae:d; do clang -O2 -Xclang -disable-llvm-passes -c $W/llvm/$u.${a%:*}.bc -o $O/$u.${a#*:}.o || echo "FAIL $u $a" & while [ $(jobs -rp | wc -l) -ge 4 ]; do wait -n; done; done; done; wait
back() { opt-23 -passes="$(cat $W/llvm/$1.txt)" $2 -o $2.$1.bc && clang -O2 -Xclang -disable-llvm-passes -c $2.$1.bc -o $3; }
$wf -O2 "${sq[@]}" -c speedtest1.c -o $O/st1.b.o; cp $O/st1.b.o $O/st1.s.o; clang -O1 "${sq[@]}" -c speedtest1.c -o $O/st1.k.o
clang "${sq[@]}" -O2 -Xclang -disable-llvm-passes -emit-llvm -c speedtest1.c -o $O/st1.bc
back all $O/st1.bc $O/st1.c.o; back none $O/st1.bc $O/st1.n.o; back nodae $O/st1.bc $O/st1.d.o
for f in $I/lua/src/*.c; do n=$(basename $f .c); [ $n = luac ] && continue
    (clang "${lua[@]}" -O2 -Xclang -disable-llvm-passes -emit-llvm -c $f -o $O/lua_$n.bc; back all $O/lua_$n.bc $O/lua_$n.c.o; back none $O/lua_$n.bc $O/lua_$n.n.o; back nodae $O/lua_$n.bc $O/lua_$n.d.o; $wf -O2 "${lua[@]}" -c $f -o $O/lua_$n.b.o) &
    while [ $(jobs -rp | wc -l) -ge 4 ]; do wait -n; done
done; wait
fi; if [[ $what = *link* ]]; then
[ -d $O/blake ] || { mkdir $O/blake; (cd $O/blake && for s in $(find $I/raddebugger/src -name "blake3*unix.S"); do clang -c $s; done); }
for p in 0 16; do
    printf '.section .text\n.p2align 4\n.skip %d, 0xcc\n.section .note.GNU-stack,"",@progbits\n' $p > $O/pad$p.s; clang -c $O/pad$p.s -o $O/pad$p.o
    for a in b s c n d k; do
        [ $a$p = k16 ] && continue
        [ $a = b ] || [ $a = s ] || [ $a = k ] || [ ! -e prog/$a.link.$p ] || continue
        clang $O/pad$p.o $O/lnk.$a.o $O/blake/blake3*unix.o -o prog/$a.link.$p -lpthread -lm -lrt -ldl &
        clang $O/pad$p.o $O/radbin.$a.o -o prog/$a.rad.$p -lpthread -lm -lrt -ldl &
        clang $O/pad$p.o $O/sqlite3.$a.o $O/st1.$a.o -o prog/$a.st.$p -lm &
        [ $a = s ] || [ $a = k ] || clang $O/pad$p.o $O/lua_*.$a.o -o prog/$a.lua.$p -lm -ldl &
        wait
    done
done
for u in lnk radbin sqlite3; do for a in b s c n d; do printf '%s %s .text %s\n' $u $a $(size -A $O/$u.$a.o | awk '$1 ~ /^\.text/ {s+=$2} END {print s}'); done; done
ls prog | wc -l; fi
