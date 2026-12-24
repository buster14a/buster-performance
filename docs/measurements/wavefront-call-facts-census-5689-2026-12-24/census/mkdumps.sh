#!/bin/bash
# mkdumps.sh W BUSTER: WFIRBIN1 dumps of every unit, before (-O2 -fno-inline) and after inlining (-O2), into W/dumps
W=$1; B=$2; I=$W/inputs; T=$W/bin/b1dump; D=$W/dumps; mkdir -p $D $W/logs
R=$(clang -print-resource-dir)
if [ ! -d $W/clanginc ]; then
    cp -r $R/include $W/clanginc
    sed -i 's/_Float16 _Complex __h/float __h/; s/_Float16 _Complex h)/float h)/' $W/clanginc/avx512fp16intrin.h $W/clanginc/avx512vlfp16intrin.h
fi
rad=(--unity-lazy -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
     '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local
     $(pkg-config --cflags freetype2) -isystem $W/clanginc -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
mkdir -p $I/raddebugger/build
one() { # NAME WAY FLAG... : one dump
    local n=$1 way=$2; shift 2
    local f=(-O2); [ $way = pre ] && f+=(-fno-inline)
    $T "${f[@]}" "$@" --dump-bin $D/$n.$way.wfir > $W/logs/$n.$way.log 2>&1 || echo "FAIL $n $way"
}
for way in pre post; do
    one sqlite3 $way --file $I/corpus/sqlite/sqlite3.c -w -I$I/corpus/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION &
    (cd $I/raddebugger/build && one lnk $way --file ../src/linker/lnk.c "${rad[@]}") &
    (cd $I/raddebugger/build && one radbin $way --file ../src/radbin/radbin_main.c "${rad[@]}") &
    (cd $I/raddebugger/build && one raddbg $way --file ../src/raddbg/raddbg_main.c "${rad[@]}") &
    wait
    for f in $I/lua/src/*.c; do
        n=$(basename $f .c); [ $n = luac ] && continue
        one lua_$n $way --file $f -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX &
        while [ $(jobs -rp | wc -l) -ge 4 ]; do wait -n; done
    done
    wait
done
