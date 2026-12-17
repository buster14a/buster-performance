#!/usr/bin/env bash
# Per-command exclusive.sh runner for Lua 5.4.8 (33 units) (#5288 census) on benchpress.
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5288"
CL="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LOCK="$HOME/buster-fast-bench/exclusive.sh"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
LUA_SCRIPTS="$HOME/buster-fast-bench/4961-fable52/corpora/lua"

export EXCLUSIVE_OWNER="antigravity-5288"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5288"

W="$ROOT/work/lua"
R="$ROOT/raw/lua"
rm -rf "$W" "$R"
mkdir -p "$W/obj_stock" "$W/obj_meta" "$W/obj_perfn" "$W/obj_exec" "$R"

mapfile -t LUA_SRCS < <(sort "$LUA_LIST")
echo "Lua unit count: ${#LUA_SRCS[@]}"

FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)

cat > "$W/unit_min.lua" <<'EOF'
local function add(a, b) return a + b end
print("ok", add(19, 23))
EOF

run_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="5288 lua: $title" "$LOCK" timeout -k 5 120 "$@"
}

# 1. Batch compile stock, meta (warm 5 reps), meta-perfn, exec
run_locked "stock batch lua33" bash -c "cd '$W/obj_stock' && taskset -c 2 '$ROOT/bin/buster-wf-cc-stock' ${FLAGS[*]} -c ${LUA_SRCS[*]}"
run_locked "meta batch lua33" bash -c "cd '$W/obj_meta' && WF_5288_WARM_REPS=5 WF_5288_GID_FILE='$W/meta.gid' WF_5288_META_OUT='$R/lua33_meta.tsv' WF_5288_UNIT_OUT='$R/lua33_unit.tsv' taskset -c 2 '$ROOT/bin/buster-wf-census-meta' --no-preamble-pool ${FLAGS[*]} -c ${LUA_SRCS[*]}"
run_locked "meta-perfn batch lua33" bash -c "cd '$W/obj_perfn' && WF_5288_WARM_REPS=5 WF_5288_GID_FILE='$W/perfn.gid' WF_5288_META_OUT='$R/lua33_perfn.tsv' taskset -c 2 '$ROOT/bin/buster-wf-census-meta-perfn' --no-preamble-pool ${FLAGS[*]} -c ${LUA_SRCS[*]}"
run_locked "exec batch lua33" bash -c "cd '$W/obj_exec' && WF_5288_GID_FILE='$W/exec.gid' WF_5288_EXEC_MAP_OUT='$R/lua33_exec_map.tsv' taskset -c 2 '$ROOT/bin/buster-wf-census-exec' --no-preamble-pool ${FLAGS[*]} -c ${LUA_SRCS[*]}"

# Verify all 33 .o files byte-identical between stock, meta, and perfn
N_EQ=0
for o in "$W/obj_stock"/*.o; do
    b=$(basename "$o")
    cmp "$W/obj_stock/$b" "$W/obj_meta/$b"
    cmp "$W/obj_stock/$b" "$W/obj_perfn/$b"
    N_EQ=$((N_EQ + 1))
done
echo "LUA33_META_BYTE_IDENTICAL_OK ($N_EQ/33 objects)"

# 2. Link stock and exec lua binaries
run_locked "link lua33 stock+exec" bash -c "
  set -euo pipefail
  '$CL' -no-pie '$W/obj_stock'/*.o -lm -ldl -o '$W/lua_stock'
  '$CL' -no-pie '$W/obj_exec'/*.o '$ROOT/bin/wf_census_rt_wrap.o' -Wl,--wrap=_exit -lm -ldl -o '$W/lua_exec'
"

# 3. Run all 5 Lua benchmark scripts + minimal unit test, verifying byte-identical stdout!
for name in arithmetic calls closures strings tables; do
    sp="$LUA_SCRIPTS/$name.lua"
    run_locked "run lua $name" bash -c "
      set -euo pipefail
      taskset -c 2 '$W/lua_stock' '$sp' > '$W/out_${name}_stock.txt'
      WF_5288_COUNTS_OUT='$R/counts_${name}.tsv' taskset -c 2 '$W/lua_exec' '$sp' > '$W/out_${name}_exec.txt'
      cmp '$W/out_${name}_stock.txt' '$W/out_${name}_exec.txt'
      echo 'LUA_${name}_OK (exec fns='\"\$(wc -l < '$R/counts_${name}.tsv')\"')'
    "
done

run_locked "run lua unit_min" bash -c "
  set -euo pipefail
  taskset -c 2 '$W/lua_stock' '$W/unit_min.lua' > '$W/out_unit_min_stock.txt'
  WF_5288_COUNTS_OUT='$R/counts_unit_min.tsv' taskset -c 2 '$W/lua_exec' '$W/unit_min.lua' > '$W/out_unit_min_exec.txt'
  cmp '$W/out_unit_min_stock.txt' '$W/out_unit_min_exec.txt'
  echo 'LUA_unit_min_OK (exec fns='\"\$(wc -l < '$R/counts_unit_min.tsv')\"')'
"

echo "ALL_LUA_CENSUS_DONE"
