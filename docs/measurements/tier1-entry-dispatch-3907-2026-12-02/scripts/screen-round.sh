#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ../settings.sh
round=$1
variants=(base short1 short2 short3 short4 long3 move1 move2 move3 move4 move5 lea fillfall)
snapshot_load
while read -r order _; do
  for ((i=0;i<${#variants[@]};i++)); do
    idx=$(( (i+order+round)%${#variants[@]} )); v=${variants[idx]}
    if [[ $v == base ]]; then binary=$PWD/../exe/lua-main-o$order; else binary=$PWD/exe/lua-$v-o$order; fi
    path=$PWD/runs/screen/calls/r$round/$order-$v
    mkdir -p "${path%/*}"
    (cd "$INPUTS/lua" && taskset -c "$BENCH_CPU" perf stat -x ';' --no-big-num -o "$path.perf" -e cycles:u,instructions:u,de_dispatch_stall_cycle_dynamic_tokens_part2.al_tokens:u,de_no_dispatch_per_slot.backend_stalls:u,de_no_dispatch_per_slot.no_ops_from_frontend:u -- "$binary" calls.lua > "$path.out")
    cmp "$path.out" "$INPUTS/ref/calls-clang0.out"
    rm "$path.out"
  done
done < ../orders.txt
snapshot_load
