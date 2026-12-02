#!/bin/bash
# measure.sh COMPILER OUT: speedtest1 and Lua by COMPILER --tier1 with tags (BUSTER_TIER1_KINDS), each run under
# callgrind, joined by #1189's gap.c. Adapted from tier1-current-slots-2553-2026-11-23/scripts/measure.sh.
set -u
S=${S:-$PWD}  # the scratch directory: inputs/ (#2553's, from benchpress's 2553-claude-frame) and bin/gap (#1189's gap.c)
compiler=$(readlink -f "$1"); mkdir -p "$2"; out=$(readlink -f "$2")
I=$S/inputs
cd "$out"; rm -f speedtest1.kinds lua.kinds
export LC_ALL=C
cp $I/st/speedtest1-unity.c .
if [ "${SKIP_ST:-0}" = 0 ]; then
BUSTER_TIER1_KINDS=$out/speedtest1.kinds "$compiler" --tier1 -fno-asynchronous-unwind-tables --tier1-report \
    -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$I/sqlite -I$I/st -o speedtest1 speedtest1-unity.c -lm > st-build.txt 2>&1 || echo "speedtest1 build failed"
fi
src=()
for s in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do src+=("$I/lua/lua-5.4.8/src/$s.c"); done
BUSTER_TIER1_KINDS=$out/lua.kinds "$compiler" --tier1 -fno-asynchronous-unwind-tables --tier1-report -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u' -o lua "${src[@]}" -lm -ldl > lua-build.txt 2>&1 || echo "lua build failed"
[ -e speedtest1 ] && objdump -d --no-show-raw-insn speedtest1 > speedtest1.dis; objdump -d --no-show-raw-insn lua > lua.dis
opts="--shrink-memory --reprepare --stats --journal wal --size ${SIZE:-5} --heap 40000000 64 --testset mix1"
run()
{
    local p=$1
    if [ "$p" = speedtest1 ]; then
        local d; d=$(mktemp -d /dev/shm/st.XXXXXX); mkdir -p "$d/tmp"
        (cd "$d" && SQLITE_TMPDIR=$d/tmp "$out/speedtest1" $opts --verify v.db 2>&1 | grep 'Verification Hash' > "$out/st.verify")
        rm -rf "$d"/v.db* ; mkdir -p "$d/tmp"
        (cd "$d" && SQLITE_TMPDIR=$d/tmp valgrind --tool=callgrind --dump-instr=yes --callgrind-out-file=$out/st.cg "$out/speedtest1" $opts s.db > /dev/null 2>&1)
        rm -rf "$d"
    else
        (cd $I/lua && valgrind --tool=callgrind --dump-instr=yes --callgrind-out-file=$out/$p.cg "$out/lua" $p.lua > $out/$p.out 2>/dev/null; cmp -s $out/$p.out $I/ref/$p-clang0.out && echo same > $out/$p.cmp || echo DIFFERENT > $out/$p.cmp)
    fi
}
export -f run; export out I opts
progs=${PROGRAMS:-speedtest1 calls tables strings arithmetic closures}
printf '%s\n' $progs | xargs -P ${JOBS:-4} -I{} bash -c 'run {}'
G=$S/bin/gap; export GAP_INSTRUCTIONS=1
[ -e st.cg ] && "$G" count speedtest1.dis st.cg '???' 0x108000 speedtest1.kinds > st.tsv 2> st.gaperr
for s in calls tables strings arithmetic closures; do [ -e $s.cg ] && "$G" count lua.dis $s.cg '???' 0x108000 lua.kinds > $s.tsv 2> $s.gaperr; done
[ "${KEEP:-0}" = 1 ] || rm -f *.cg
for f in st calls tables strings arithmetic closures; do [ -e $f.tsv ] && awk -F'\t' -v f=$f '$1=="#total"{t=$2} $1=="#check"{c=c" "$2"="$3} END{print f, t, c}' $f.tsv; done
cat st.verify 2>/dev/null; cat *.cmp 2>/dev/null | sort | uniq -c
