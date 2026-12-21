#!/bin/bash
# prof_v1.sh: cycle samples (user, every 100,003 cycles) of speedtest1 and radbin for a few configurations, as
# address lists for a join with the disassembly. One hold of the lock.
set -u
D=$HOME/buster-fast-bench/optfam-claude
W=/dev/shm/optfam-claude
mkdir -p "$D/prof" "$W/home"
for cfg in wf clang-O0 0.0 clang-O2
do
    B=$D/bin/$cfg
    rm -f "$W/st.db" "$W/st.db-wal" "$W/st.db-shm" "$W/st.db-journal"
    perf record -q -e cycles:u -c 100003 -o "$W/p.data" -- taskset -c 2 "$B/speedtest1" --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 "$W/st.db" > /dev/null 2>&1
    echo "$cfg st $?"
    perf script -i "$W/p.data" -F ip,sym 2> /dev/null | zstd -q > "$D/prof/$cfg.st.ips.zst"
    rm -f "$W/out.rdi"
    HOME=$W/home perf record -q -e cycles:u -c 100003 -o "$W/p.data" -- taskset -c 2 "$B/radbin" --rdi "$W/raddbg_c0g" "--out:$W/out.rdi" --thread_count:1 > /dev/null 2>&1
    echo "$cfg rad $?"
    perf script -i "$W/p.data" -F ip,sym 2> /dev/null | zstd -q > "$D/prof/$cfg.rad.ips.zst"
done
rm -f "$W/p.data"
