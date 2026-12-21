#!/bin/bash
# prof.sh: radbin's branch misses and cycles by symbol, both arms (buster#5744); through exclusive.sh.
set -u
D=$HOME/buster-fast-bench/5744-claude
W=/dev/shm/5744-claude
P=$D/prof
mkdir -p "$P" "$W/home"
for cfg in base head
do
    rm -f "$W/out.rdi"
    HOME=$W/home perf record -q -e branch-misses:u -c 2000 -o "$W/$cfg.bm.data" -- taskset -c 2 "$D/bin/$cfg/radbin" --rdi "$W/raddbg_c0g" "--out:$W/out.rdi" --thread_count:1 > /dev/null 2>&1
    rm -f "$W/out.rdi"
    HOME=$W/home perf record -q -e cycles:u -c 200000 -o "$W/$cfg.cyc.data" -- taskset -c 2 "$D/bin/$cfg/radbin" --rdi "$W/raddbg_c0g" "--out:$W/out.rdi" --thread_count:1 > /dev/null 2>&1
    perf report -q -i "$W/$cfg.bm.data" --sort sym --stdio 2> /dev/null | head -25 > "$P/$cfg.bm.txt"
    perf report -q -i "$W/$cfg.cyc.data" --sort sym --stdio 2> /dev/null | head -25 > "$P/$cfg.cyc.txt"
done
rm -f "$W"/*.data
