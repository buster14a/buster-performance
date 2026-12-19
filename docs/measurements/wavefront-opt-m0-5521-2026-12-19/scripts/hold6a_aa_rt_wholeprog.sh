#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5521-m0-agy"
BIN="$DIR/bin"
OUT="$DIR/out/aa_runtime"
RTB="$DIR/rt_bins"
LUA_SCRIPTS="$DIR/repo/tests/wavefront/lua"
mkdir -p "$OUT" /dev/shm/wf_aa_rt

echo "=== PRE-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8

{
    # 1. speedtest1 (clang_o2_z5 AND wf_o0) across 3 placements x 25 paired rounds (75 pairs each)
    for cfg in clang_o2_z5 wf_o0; do
        for p in 0 1040 2096; do
            src="$RTB/st1/speedtest1_${cfg}_p${p}"
            cp "$src" "/dev/shm/wf_aa_rt/st1_${cfg}_p${p}_A"
            cp "$src" "/dev/shm/wf_aa_rt/st1_${cfg}_p${p}_B"
            echo ">>> AA speedtest1 ${cfg} p${p}"
            "$BIN/wf_opt_bench" --pair-run --cpu 2 --reps 25 \
                --label-a "A" --label-b "B" \
                --pre-cmd "rm -f /dev/shm/wf_aa_rt/aa.db /dev/shm/wf_aa_rt/aa.db-wal /dev/shm/wf_aa_rt/aa.db-shm /dev/shm/wf_aa_rt/aa.db-journal" \
                --raw "$OUT/st1_${cfg}_p${p}.tsv" -- \
                "/dev/shm/wf_aa_rt/st1_${cfg}_p${p}_A" --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 /dev/shm/wf_aa_rt/aa.db \
                ::: \
                "/dev/shm/wf_aa_rt/st1_${cfg}_p${p}_B" --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 /dev/shm/wf_aa_rt/aa.db
        done
    done

    # 2. Lua 5.4.8 (clang_o2_z5) across 3 link orders x 5 scripts x 25 paired rounds (75 pairs per script)
    for ord in ord0 ord1 ord2; do
        src="$RTB/lua/lua_clang_o2_z5_${ord}"
        cp "$src" "/dev/shm/wf_aa_rt/lua_${ord}_A"
        cp "$src" "/dev/shm/wf_aa_rt/lua_${ord}_B"
        for s in arithmetic calls closures strings tables; do
            echo ">>> AA lua clang_o2_z5 ${ord} ${s}"
            "$BIN/wf_opt_bench" --pair-run --cpu 2 --reps 25 \
                --label-a "A" --label-b "B" \
                --raw "$OUT/lua_${ord}_${s}.tsv" -- \
                "/dev/shm/wf_aa_rt/lua_${ord}_A" "$LUA_SCRIPTS/${s}.lua" \
                ::: \
                "/dev/shm/wf_aa_rt/lua_${ord}_B" "$LUA_SCRIPTS/${s}.lua"
        done
    done
} | tee "$OUT/part1_wholeprog.txt"

rm -rf /dev/shm/wf_aa_rt
echo "=== POST-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
