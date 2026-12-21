#!/bin/bash
set -euo pipefail
D=~/buster-fast-bench/5238-deepseek
IN=$D/inputs
BASE=$D/buster-wf-cc-base
HEAD=$D/buster-wf-cc-head
WB=$D/wf_bench
CPU=2
T=/dev/shm/wf_lua_bench_5238
rm -rf "$T"; mkdir -p "$T"
lua=(); while IFS= read -r f; do lua+=("$f"); done < <(find "$IN/lua/src" -maxdepth 1 -type f -name "*.c" ! -name "luac.c" | LC_ALL=C sort)
echo "=== lua33_batch shm cwd copies4 ==="
$WB --cpu "$CPU" -C "$T" --reps 31 --repeat 2 --sibling-max 2 --copies 4 --copy-dir /dev/shm --pair -- \
  base "$BASE" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}" \
  ::: head "$HEAD" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}" | tail -n 15
rm -rf "$T"
