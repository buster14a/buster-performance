#!/usr/bin/env bash
# measure.sh COMPILER OUT [PROGRAMS...]: compile speedtest1 and Lua 5.4.8 by COMPILER --tier1 (34 objects, as
# buster-performance's incoming-spill-homes-2553 record does), with #1189's origin tags (BUSTER_TIER1_KINDS), link
# them non-PIE, run each program under callgrind and join the counts with gap.c; OUT/summary.txt sums the tags.
set -u
S=/tmp/claude-0/-home-user/df9fcf9e-b1ce-56aa-9817-5ce73d395774/scratchpad
I=$S/inputs
compiler=$(readlink -f "$1"); mkdir -p "$2"; out=$(readlink -f "$2"); shift 2
programs=${*:-speedtest1 calls tables strings arithmetic closures}
export LC_ALL=C
cd "$out"
common=(--tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=x86-64 -c)
build()
{
    local name=$1
    local args=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u' "$I/lua-5.4.8/src/$name.c")
    if [ "$name" = speedtest1 ]; then
        args=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$I/corpus/sqlite" "-I$I" "$I/speedtest1-unity.c")
    fi
    rm -f "$name.tags"
    BUSTER_TIER1_KINDS=$out/$name.tags "$compiler" "${common[@]}" "${args[@]}" -o "$name.o" > "$name.log" 2>&1 || echo "build $name failed"
}
export -f build; export compiler out I; export common_s="${common[*]}"
lua_units="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
if [ ! -e lua ] || [ ! -e speedtest1 ]; then
    for n in speedtest1 $lua_units; do echo $n; done | xargs -P ${JOBS:-4} -I{} bash -c "common=($common_s); $(declare -f build); build {}"
    cat speedtest1.tags > speedtest1.kinds
    : > lua.kinds; for n in $lua_units; do cat $n.tags >> lua.kinds; done
    clang -no-pie speedtest1.o -lm -o speedtest1
    clang -no-pie $(for n in $lua_units; do printf '%s.o ' $n; done) -lm -ldl -o lua
    objdump -d --no-show-raw-insn speedtest1 > speedtest1.dis
    objdump -d --no-show-raw-insn lua > lua.dis
fi
opts="--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1"
run()
{
    local p=$1
    if [ "$p" = speedtest1 ]; then
        local d; d=$(mktemp -d /dev/shm/st.XXXXXX)
        (cd "$d" && "$out/speedtest1" $opts --verify v.db 2>&1 | grep 'Verification Hash' > "$out/st.verify")
        rm -rf "$d"/v.db*
        (cd "$d" && valgrind --tool=callgrind --dump-instr=yes --compress-pos=no --callgrind-out-file=$out/speedtest1.cg "$out/speedtest1" $opts s.db > /dev/null 2>&1)
        rm -rf "$d"
    else
        (cd $I/scripts && valgrind --tool=callgrind --dump-instr=yes --compress-pos=no --callgrind-out-file=$out/$p.cg "$out/lua" $p.lua > $out/$p.out 2>/dev/null)
    fi
}
export -f run; export opts
printf '%s\n' $programs | xargs -P ${JOBS:-4} -I{} bash -c 'run {}'
for p in $programs; do
    [ -e $p.cg ] || continue
    if [ $p = speedtest1 ]; then b=speedtest1; else b=lua; fi
    $S/bin/gap count $b.dis $p.cg $out/$b 0 $b.kinds > $p.tsv 2> $p.gaperr
done
{
  cat st.verify 2>/dev/null
  for f in $programs; do [ -e $f.tsv ] || continue
    awk -F'\t' -v f=$f '$1=="#total"{t=$2} $1 !~ /^#/ { k[$2]+=$4; if ($1=="luaV_execute"||$1=="sqlite3VdbeExec") h[$2]+=$4 } $1=="#check" {c=c" "$2"="$3} END { printf "%-10s total %d edge %d", f, t, k["e"]+k["h"]+k["x"]+k["T"]+k["t"]+k["U"]+k["u"]; n=split("e h x T t U u S L C R",L," "); for(i=1;i<=n;i++) printf " %s=%d", L[i], k[L[i]]; printf " | hot"; for(i=1;i<=n;i++) printf " %s=%d", L[i], h[L[i]]; printf " |%s\n", c }' $f.tsv
  done
} > summary.txt
cat summary.txt
