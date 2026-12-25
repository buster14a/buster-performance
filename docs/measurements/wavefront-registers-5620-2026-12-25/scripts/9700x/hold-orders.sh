#!/bin/bash
# hold-orders.sh ROUNDS ARM...: Lua's five scripts with each arm's five link orders, on CPU 2, in one hold
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); rounds=$1; shift; arms=("$@"); A=$#; W=/dev/shm/5620o; rm -rf $W; mkdir -p $W $D/out; o=$D/out/orders.txt
echo "# rounds $rounds ${arms[*]} $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg) $(uname -r)" >> $o; cp $D/orders/* $W/; sha256sum $W/* | cut -c1-16,65- | sed 's/^/# /' >> $o
for ((r = 0; r <= rounds; r += 1)); do for k in 0 1 2 3 4; do for ((i = 0; i < A; i += 1)); do
    a=${arms[$(( ((r % 2 ? A - 1 - i : i) + r + k) % A ))]}
    for s in arithmetic calls closures strings tables; do
        (cd "$D/lua" && perf stat -x, -e cycles:u,cycles:k,instructions:u,branch-misses:u -o $W/s taskset -c 2 $W/$a.$k $s.lua > $W/t 2>&1); e=$?
        echo "lua.$s $a $r $e $(grep -E 'cycles|instr|branch' $W/s | cut -d, -f1 | tr '\n' ' ')$(md5sum < $W/t | cut -c1-8) $k" >> $o
    done
done; done; done; echo "# end $(date -u +%FT%TZ)" >> $o; rm -rf $W
