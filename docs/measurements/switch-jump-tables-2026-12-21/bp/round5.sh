#!/bin/bash
# round.sh ROUND ORDER...: one hold of the 9700X lock for buster#5744's A/B (call it through exclusive.sh).
# Programs (speedtest1 mix1 size 5, Lua's five scripts, radbin on raddbg_c0g) and compiles (sqlite3.c, raddbg_main.c,
# 10 each) for every arm in ORDER, pinned to CPU 2, under perf stat; outputs in out/rROUND/.
set -u
D=$HOME/buster-fast-bench/5744-claude
W=/dev/shm/5744-claude
round=$1
shift
out=$D/out5/r$round
mkdir -p "$out" "$W/home"
[ -f "$W/raddbg_c0g" ] || cp "$D/raddbg_c0g" "$W/raddbg_c0g"
EV='{cycles:u,instructions:u,branches:u,branch-misses:u,cycles:k}'
{
    echo "hold $(date -u +%FT%TZ) r$round order=$* load=$(cut -d' ' -f1-3 /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
} >> "$D/out5/holds.log"
stat_run()
{
    label=$1
    shift
    perf stat -x, -o "$out/$cfg.$label.csv" -e "$EV" -e duration_time,task-clock -- taskset -c 2 "$@" > /dev/null 2> "$W/err.txt"
    echo "$cfg $label $?" >> "$out/status.txt"
}
RADF="-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -I../src -I../local $(pkg-config --cflags freetype2)"
SQF="-c -w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$D/inputs/sqlite"
for cfg in "$@"
do
    B=$D/bin/$cfg
    rm -f "$W/st.db" "$W/st.db-wal" "$W/st.db-shm" "$W/st.db-journal"
    stat_run st "$B/speedtest1" --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 "$W/st.db"
    for s in arithmetic calls closures strings tables
    do
        stat_run "lua_$s" "$B/lua" "$D/lua/$s.lua"
    done
    rm -f "$W/out.rdi"
    HOME=$W/home stat_run rad "$B/radbin" --rdi "$W/raddbg_c0g" "--out:$W/out.rdi" --thread_count:1
    for k in 1 2 3 4 5 6 7 8 9 10
    do
        stat_run "cc_sqlite.$k" "$D/cc/$cfg" $SQF "$D/inputs/sqlite/sqlite3.c" -o "$W/sq_$cfg.o"
        (cd "$D/inputs/raddebugger/build" && stat_run "cc_raddbg.$k" "$D/cc/$cfg" $RADF ../src/raddbg/raddbg_main.c -o "$W/rd_$cfg.o")
    done
done
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6 >> "$D/out5/holds.log"
echo "end $(date -u +%FT%TZ) load=$(cut -d' ' -f1-3 /proc/loadavg)" >> "$D/out5/holds.log"
