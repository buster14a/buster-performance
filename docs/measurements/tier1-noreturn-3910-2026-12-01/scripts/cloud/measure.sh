#!/bin/bash
# measure.sh COMPILER OUT: speedtest1 and Lua by COMPILER --tier1, each run under callgrind: totals and per-function
# counts (callgrind_annotate). #3895's scripts/cloud/measure.sh without #1189's tags.
set -u
S=${S:-$(dirname $(readlink -f $0))}
compiler=$(readlink -f "$1"); mkdir -p "$2"; out=$(readlink -f "$2")
I=$S/inputs
cd "$out"
export LC_ALL=C
cp $I/st/speedtest1-unity.c .
"$compiler" --tier1 -fno-asynchronous-unwind-tables --tier1-report \
    -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$I/sqlite -I$I/st -o speedtest1 speedtest1-unity.c -lm > st-build.txt 2>&1 || echo "speedtest1 build failed"
src=()
for s in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do src+=("$I/lua/lua-5.4.8/src/$s.c"); done
"$compiler" --tier1 -fno-asynchronous-unwind-tables --tier1-report -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u' -o lua "${src[@]}" -lm -ldl > lua-build.txt 2>&1 || echo "lua build failed"
opts="--shrink-memory --reprepare --stats --journal wal --size ${SIZE:-5} --heap 40000000 64 --testset mix1"
run()
{
    local p=$1
    if [ "$p" = speedtest1 ]; then
        local d; d=$(mktemp -d /dev/shm/st.XXXXXX); mkdir -p "$d/tmp"
        (cd "$d" && SQLITE_TMPDIR=$d/tmp "$out/speedtest1" $opts --verify v.db 2>&1 | grep 'Verification Hash' > "$out/st.verify")
        rm -rf "$d"/v.db* ; mkdir -p "$d/tmp"
        (cd "$d" && SQLITE_TMPDIR=$d/tmp valgrind --tool=callgrind --callgrind-out-file=$out/st.cg "$out/speedtest1" $opts s.db > /dev/null 2>&1)
        rm -rf "$d"
    else
        (cd $I/lua && valgrind --tool=callgrind --callgrind-out-file=$out/$p.cg "$out/lua" $p.lua > $out/$p.out 2>/dev/null; cmp -s $out/$p.out $I/ref/$p-clang0.out && echo same > $out/$p.cmp || echo DIFFERENT > $out/$p.cmp)
    fi
}
export -f run; export out I opts
progs=${PROGRAMS:-speedtest1 calls tables strings arithmetic closures}
printf '%s\n' $progs | xargs -P ${JOBS:-4} -I{} bash -c 'run {}'
for f in *.cg; do callgrind_annotate --threshold=100 $f 2>/dev/null | sed 's/ \[[^]]*\]$//' > ${f%.cg}.functions.txt; done
for f in *.functions.txt; do echo "${f%.functions.txt} $(awk '/PROGRAM TOTALS/ {gsub(",", "", $1); print $1}' $f)"; done
cat st.verify 2>/dev/null; cat *.cmp 2>/dev/null | sort | uniq -c
