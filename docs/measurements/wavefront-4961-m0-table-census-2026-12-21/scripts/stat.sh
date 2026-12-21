#!/usr/bin/env bash
# stat.sh CORPUS REPS: cold compiles of the stock driver on CPU 2 under perf stat, two passes of four events (none multiplexed). One lock hold.
set -euo pipefail
DIR=~/buster-fast-bench/m0-census-claude
OUT=/dev/shm/m0-census; mkdir -p "$OUT" "$DIR/res"
source "$DIR/corp.sh"; args_for "$1"
cd "$DIR"
env -i setarch -R taskset -c 2 "$DIR/cc-stock" "${ARGS[@]}"
cat /proc/loadavg > "$DIR/res/$1.stat.txt"
perf stat -r "$2" -e cycles:u,cycles:k,instructions:u,page-faults -- env -i setarch -R taskset -c 2 "$DIR/cc-stock" "${ARGS[@]}" 2>> "$DIR/res/$1.stat.txt"
perf stat -r "$2" -e L1-dcache-load-misses:u,l2_cache_req_stat.ls_rd_blk_c:u,ls_dmnd_fills_from_sys.local_ccx:u,ls_dmnd_fills_from_sys.dram_io_near:u -- env -i setarch -R taskset -c 2 "$DIR/cc-stock" "${ARGS[@]}" 2>> "$DIR/res/$1.stat.txt"
cat /proc/loadavg >> "$DIR/res/$1.stat.txt"
grep -E "cycles|instructions|faults|misses|blk|fills|elapsed" "$DIR/res/$1.stat.txt"
rm -rf "$OUT"
