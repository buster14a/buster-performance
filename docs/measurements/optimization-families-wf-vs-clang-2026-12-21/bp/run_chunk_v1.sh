#!/bin/bash
# run_chunk_v1.sh MODE ROUND CFG...: the runs of one hold of the 9700X's lock (call it through exclusive.sh).
#   MODE prog  speedtest1, Lua's five scripts and radbin under perf stat, user/kernel cycles, instructions, branches
#   MODE mech, mech2  the same programs with the memory, cache and front-end counters (MODE_events.txt)
#   MODE t2    the Track-2 harness (self-timed)
#   MODE al    the array-loops harness (self-timed)
# Everything runs pinned to CPU 2; outputs go to out/MODE.rROUND/CFG.*; status.txt has one line per run (exit status).
set -u
D=$HOME/buster-fast-bench/optfam-claude
W=/dev/shm/optfam-claude
mode=$1
round=$2
shift 2
out=$D/out/$mode.r$round
mkdir -p "$out" "$W/home"
[ -f "$W/raddbg_c0g" ] || cp "$D/rad/raddbg_c0g" "$W/raddbg_c0g"
[ -d "$W/lua" ] || cp -r "$D/lua" "$W/lua"
case $mode in
    prog) EV='{cycles:u,instructions:u,branches:u,branch-misses:u,cycles:k}' ;;
    mech*) EV=$(cat "$D/${mode}_events.txt") ;;
esac
{
    echo "hold $(date -u +%FT%TZ) $mode r$round n=$# load=$(cut -d' ' -f1-3 /proc/loadavg)"
} >> "$D/out/holds.log"

stat_run()
{
    label=$1
    shift
    perf stat -x, -o "$out/$cfg.$label.csv" -e "$EV" -e duration_time,task-clock,page-faults -- taskset -c 2 "$@" > /dev/null 2> "$W/err.txt"
    rc=$?
    echo "$cfg $label $rc" >> "$out/status.txt"
}

for cfg in "$@"
do
    B=$D/bin/$cfg
    case $mode in
        prog|mech*)
            rm -f "$W/st.db" "$W/st.db-wal" "$W/st.db-shm" "$W/st.db-journal"
            stat_run st "$B/speedtest1" --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 "$W/st.db"
            for s in arithmetic calls closures strings tables
            do
                stat_run "lua_$s" "$B/lua" "$W/lua/$s.lua"
            done
            rm -f "$W/out.rdi"
            HOME=$W/home stat_run rad "$B/radbin" --rdi "$W/raddbg_c0g" "--out:$W/out.rdi" --thread_count:1
            if [ "$round" = 1 ] && [ "$mode" = prog ]; then
                echo "$cfg $(sha256sum < "$W/out.rdi" | cut -c1-16)" >> "$out/rad_sha.txt"
            fi
            ;;
        t2)
            taskset -c 2 "$B/t2" bench all 0 > "$out/$cfg.t2.txt" 2> "$W/err.txt"
            echo "$cfg t2 $?" >> "$out/status.txt"
            ;;
        al)
            taskset -c 2 "$B/al" bench all 0 > "$out/$cfg.al.txt" 2> "$W/err.txt"
            echo "$cfg al $?" >> "$out/status.txt"
            ;;
    esac
done
echo "end  $(date -u +%FT%TZ) $mode r$round" >> "$D/out/holds.log"
