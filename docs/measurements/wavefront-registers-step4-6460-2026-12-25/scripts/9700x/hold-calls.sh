#!/bin/bash
# hold-calls.sh DIR ROUNDS "SEEDS" ARM...: Lua's calls script, on CPU 2, arms rotated: "arm seed round cycles:u instructions:u branch-misses:u"
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); d=$1; n=$2; seeds=$3; shift 3; arms=("$@"); A=$#; W=/dev/shm/6460c; rm -rf $W; mkdir -p $W
for s in $seeds; do for a in "${arms[@]}"; do cp $D/$d/$a.lua.$s $W/; done; done; cd $D/lua; echo "# $(date -u +%FT%TZ) $(uname -r) rounds $n arms ${arms[*]}"
for ((r = 1; r <= n; r += 1)); do for s in $seeds; do for ((i = 0; i < A; i += 1)); do a=${arms[$(( ((r % 2 ? A - 1 - i : i) + r + s) % A ))]}
perf stat -x, -e cycles:u,instructions:u,branch-misses:u -o $W/s taskset -c 2 $W/$a.lua.$s calls.lua > $W/t 2>&1 || echo "# FAIL $a $s"; echo "$a $s $r $(grep -E 'cycles|instr|branch' $W/s | cut -d, -f1 | tr '\n' ' ')$(grep -v 'TOTAL\|\.[0-9][0-9][0-9]s$' $W/t | md5sum | cut -c1-8)"; done; done; done; rm -rf $W
