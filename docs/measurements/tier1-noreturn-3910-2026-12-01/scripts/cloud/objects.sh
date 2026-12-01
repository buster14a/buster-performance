#!/bin/bash
# objects.sh COMPILER REV: REV's objects for the 9700X campaign (buster#3910), in obj-REV/: Lua's 33 units by COMPILER
# --tier1 -S, each order's copy padded by pad.py (#3895's: every function moved by 0 to 63 bytes of NOPs after its
# alignment, hashed from the order, the file and the function; order 0 none) and assembled by GNU as, in oORDER/ for
# orders 0 to 32; speedtest1-unity.c the same way, in sPADDING/ for paddings 0 to 31.
set -eu
S=$(dirname $(readlink -f $0))
compiler=$(readlink -f "$1"); rev=$2
I=$S/inputs
out=$S/obj-$rev; rm -rf $out; mkdir -p $out/s-lua $out/s-st
units="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
for u in $units; do
    "$compiler" --tier1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u' -S -o $out/s-lua/$u.s $I/lua/lua-5.4.8/src/$u.c
done
"$compiler" --tier1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$I/sqlite -I$I/st -S -o $out/s-st/speedtest1.s $I/st/speedtest1-unity.c
lua_order() {
    local o=$1 d=$out/o$1
    python3 -I $S/pad.py $out/s-lua $d.s $o
    mkdir -p $d
    for u in $units; do as -o $d/$u.o $d.s/$u.s; done
    rm -rf $d.s
}
st_padding() {
    local p=$1 d=$out/s$1
    python3 -I $S/pad.py $out/s-st $d.s $p
    mkdir -p $d
    as -o $d/speedtest1.o $d.s/speedtest1.s
    rm -rf $d.s
}
export -f lua_order st_padding; export S out units
seq 0 32 | xargs -P ${JOBS:-4} -I{} bash -c 'lua_order {}'
seq 0 31 | xargs -P ${JOBS:-4} -I{} bash -c 'st_padding {}'
(cd $out && find o* s[0-9]* -name '*.o' | sort | xargs sha256sum) > $S/objects-$rev.sha256
echo "$rev: $(wc -l < $S/objects-$rev.sha256) objects"
