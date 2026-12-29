#!/usr/bin/env bash
set -euo pipefail
LLVM23="/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin"
export PATH="$LLVM23:$PATH"
INPUTS="/home/david/buster-fast-bench/agy-6604-m1/wavefront-inputs"
cd ~/buster-fast-bench/agy-6604-m1
CC="$PWD/gates-tmp/buster-cc"
CC_V3="$PWD/gates-tmp-v3/buster-cc"

WORK="/tmp/m1_batches"
rm -rf "$WORK" && mkdir -p "$WORK/lua_p" "$WORK/lua_g" "$WORK/lua_c" "$WORK/lua_v3" "$WORK/musl_p" "$WORK/musl_g" "$WORK/musl_c"

python3 - "$INPUTS" "$WORK" <<'PY' > "$WORK/batch_stats.env"
import os, sys
inputs, work = sys.argv[1], sys.argv[2]

# lua33 (exact corpora.h: all *.c in lua/src except luac.c)
lua_src = os.path.join(inputs, "lua/src")
lua_units = []
for fn in sorted(os.listdir(lua_src)):
    if fn.endswith(".c") and fn != "luac.c":
        lua_units.append((fn[:-2], os.path.join(lua_src, fn)))
lua_bytes = sum(os.path.getsize(p) for _, p in lua_units)
for suf in ("p", "g", "c", "v3"):
    with open(f"{work}/lua_{suf}.mf", "w") as out:
        out.write("#buster-wf-manifest-v1\n")
        for i, (stem, path) in enumerate(lua_units):
            out.write(f"job j{i}\nsrc {path}\nobj {work}/lua_{suf}/{stem}.o\ndep \ntarget \n\n")

# musl1336 (exact corpora.h: x86_64 first across all parts, then generic, global basename dedup)
musl_src = os.path.join(inputs, "corpus/libc/musl/src")
parts = sorted(d for d in os.listdir(musl_src) if os.path.isdir(os.path.join(musl_src, d)))
seen = set()
musl_units = []
for pass_idx in (0, 1):
    for part in parts:
        d = os.path.join(musl_src, part, "x86_64") if pass_idx == 0 else os.path.join(musl_src, part)
        if not os.path.isdir(d):
            continue
        for fn in sorted(os.listdir(d)):
            if fn.endswith(".c") and fn not in seen:
                seen.add(fn)
                musl_units.append((fn[:-2], os.path.join(d, fn)))
musl_bytes = sum(os.path.getsize(p) for _, p in musl_units)
for suf in ("p", "g", "c"):
    with open(f"{work}/musl_{suf}.mf", "w") as out:
        out.write("#buster-wf-manifest-v1\n")
        for i, (stem, path) in enumerate(musl_units):
            out.write(f"job j{i}\nsrc {path}\nobj {work}/musl_{suf}/{stem}.o\ndep \ntarget \n\n")

print(f"LUA_N={len(lua_units)}")
print(f"LUA_BYTES={lua_bytes}")
print(f"MUSL_N={len(musl_units)}")
print(f"MUSL_BYTES={musl_bytes}")
PY
. "$WORK/batch_stats.env"

LUA_FLAGS="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c"
MUSL_FLAGS="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$INPUTS/corpus/libc/musl/arch/x86_64 -I$INPUTS/corpus/libc/musl/arch/generic -I$INPUTS/corpus/musl-generated/obj/src/internal -I$INPUTS/corpus/libc/musl/src/include -I$INPUTS/corpus/libc/musl/src/internal -I$INPUTS/corpus/musl-generated/obj/include -I$INPUTS/corpus/libc/musl/include -c"

echo "=== Batch unit counts & bytes: lua=$LUA_N ($LUA_BYTES B), musl=$MUSL_N ($MUSL_BYTES B) ==="

# Warm outputs + verify lua33 Zen 5 vs v3 byte-identity + llvm-dwarfdump --verify
"$CC" $LUA_FLAGS "@$WORK/lua_p.mf"
"$CC" -g1 $LUA_FLAGS "@$WORK/lua_g.mf"
"$CC" $LUA_FLAGS "@$WORK/lua_c.mf"
"$CC_V3" -g1 $LUA_FLAGS "@$WORK/lua_v3.mf"
LUA_DIFF=0
for f in "$WORK/lua_g"/*.o; do
    b="$(basename "$f")"
    cmp -s "$f" "$WORK/lua_v3/$b" || LUA_DIFF=$((LUA_DIFF + 1))
done
echo "LUA33_ZEN5_VS_V3_DIFFS=$LUA_DIFF"
llvm-dwarfdump --verify "$WORK/lua_g"/*.o > /dev/null && echo "LUA33_DWARFDUMP_VERIFY=PASS"
LUA_SZ_P=$(du -sb "$WORK/lua_p"/*.o | awk '{s+=$1} END{print s}')
LUA_SZ_G=$(du -sb "$WORK/lua_g"/*.o | awk '{s+=$1} END{print s}')
echo "LUA33_OBJ_BYTES: plain=$LUA_SZ_P g1=$LUA_SZ_G delta=$((LUA_SZ_G - LUA_SZ_P))"

"$CC" $MUSL_FLAGS "@$WORK/musl_p.mf"
"$CC" -g1 $MUSL_FLAGS "@$WORK/musl_g.mf"
"$CC" $MUSL_FLAGS "@$WORK/musl_c.mf"
MUSL_SZ_P=$(du -sb "$WORK/musl_p"/*.o | awk '{s+=$1} END{print s}')
MUSL_SZ_G=$(du -sb "$WORK/musl_g"/*.o | awk '{s+=$1} END{print s}')
echo "MUSL1336_OBJ_BYTES: plain=$MUSL_SZ_P g1=$MUSL_SZ_G delta=$((MUSL_SZ_G - MUSL_SZ_P))"

echo "=== 1. Paired lua33 ($LUA_N units) plain vs -g1 vs ctrl ==="
./build/wf_bench --pair --reps 15 --copies 8 --core-cycles --bytes "$LUA_BYTES" \
  --raw pair-m1/lua33_g1.raw \
  -- plain "$CC" $LUA_FLAGS "@$WORK/lua_p.mf" \
  ::: g1   "$CC" -g1 $LUA_FLAGS "@$WORK/lua_g.mf" \
  ::: ctrl "$CC" $LUA_FLAGS "@$WORK/lua_c.mf" \
  | tee pair-m1/lua33_g1.txt | tail -n 14

echo "=== 2. Paired musl1336 ($MUSL_N units) plain vs -g1 vs ctrl ==="
./build/wf_bench --pair --reps 10 --copies 8 --core-cycles --bytes "$MUSL_BYTES" \
  --raw pair-m1/musl1336_g1.raw \
  -- plain "$CC" $MUSL_FLAGS "@$WORK/musl_p.mf" \
  ::: g1   "$CC" -g1 $MUSL_FLAGS "@$WORK/musl_g.mf" \
  ::: ctrl "$CC" $MUSL_FLAGS "@$WORK/musl_c.mf" \
  | tee pair-m1/musl1336_g1.txt | tail -n 14

echo "=== 3. perf stat -r 5 on lua33 & musl1336 ==="
{
  echo "--- lua33 PLAIN ---"
  taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults "$CC" $LUA_FLAGS "@$WORK/lua_p.mf" 2>&1
  echo "--- lua33 -g1 ---"
  taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults "$CC" -g1 $LUA_FLAGS "@$WORK/lua_g.mf" 2>&1
  echo "--- musl1336 PLAIN ---"
  taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults "$CC" $MUSL_FLAGS "@$WORK/musl_p.mf" 2>&1
  echo "--- musl1336 -g1 ---"
  taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults "$CC" -g1 $MUSL_FLAGS "@$WORK/musl_g.mf" 2>&1
} | tee pair-m1/batches_perf_stat.txt

rm -rf "$WORK"
