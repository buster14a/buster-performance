#!/bin/bash
# build.sh W: unoptimized bitcode of the units, then clang's -O2 pipeline as it is ("all"), without the passes for facts over call sites
# ("none": ipsccp and called-value-propagation; "nodae": also deadargelim), and what ipsccp still finds behind the whole pipeline ("late")
W=$1; I=$W/inputs; L=$W/llvm; cd $L
rad=(-w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -I../src -I../local $(pkg-config --cflags freetype2))
bc=(-O2 -Xclang -disable-llvm-passes -emit-llvm -c)
(cd $I/raddebugger/build; clang "${rad[@]}" "${bc[@]}" ../src/linker/lnk.c -o $L/lnk.bc & clang "${rad[@]}" "${bc[@]}" ../src/radbin/radbin_main.c -o $L/radbin.bc & clang "${rad[@]}" "${bc[@]}" ../src/raddbg/raddbg_main.c -o $L/raddbg.bc & clang -w "${bc[@]}" -I$I/corpus/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION $I/corpus/sqlite/sqlite3.c -o $L/sqlite3.bc; wait)
P=$(opt-23 -passes='default<O2>' -print-pipeline-passes -disable-output e.bc)
echo "$P" > all.txt
sed 's/,ipsccp,called-value-propagation,/,/' all.txt > none.txt
sed 's/)),deadargelim,/)),/' none.txt > nodae.txt
cmp -s all.txt none.txt && echo "FAIL none"; cmp -s none.txt nodae.txt && echo "FAIL nodae"
wc -c all.txt none.txt nodae.txt | head -3
ls -la *.bc
