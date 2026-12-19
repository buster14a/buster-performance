#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/5505-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
BIN="$WORK/bin"
RAW="$WORK/raw/part2"
mkdir -p "$RAW"

rm -rf "$WORK/src_p2"
cp -a "$WORK/src" "$WORK/src_p2"
cp -f "$WORK/scripts/c5505_proto.h" "$WORK/src_p2/src/buster/compiler/c5505_proto.h"
python3 "$WORK/scripts/apply_proto.py"

# Build 3 placements for stock + Arms 1, 2, 3 (pad-$P.o linked FIRST!)
for P in 0 1040 2096; do
  "$CLANG" -O3 -march=znver5 -DWF_PAD_BYTES=$P -c "$WORK/src/tools/wavefront/wf_pad.c" -o "$BIN/pad_${P}.o"
done

build_arm() {
  local name="$1"
  local srcd="$2"
  local extra="$3"
  "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror $extra \
    -I"$srcd/src" -c "$srcd/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_${name}.o"
  readelf -SW "$BIN/wf_cc_${name}.o" > "$RAW/sections_${name}.txt"
  for P in 0 1040 2096; do
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -static \
      -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
      "$BIN/pad_${P}.o" "$BIN/wf_cc_${name}.o" -o "$BIN/buster-wf-cc-${name}-p${P}"
  done
  # Also -gline-tables-only for p0 (for zero-skid LBR/perf annotate)
  "$CLANG" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror $extra \
    -I"$srcd/src" -c "$srcd/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_${name}_g.o"
  "$CLANG" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -static \
    -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    "$BIN/pad_0.o" "$BIN/wf_cc_${name}_g.o" -o "$BIN/buster-wf-cc-${name}-p0-g"
}

build_arm stock "$WORK/src" ""
build_arm pA    "$WORK/src_p2" "-DWF_C5505_ARM=1"
build_arm pB    "$WORK/src_p2" "-DWF_C5505_ARM=2"
build_arm pC    "$WORK/src_p2" "-DWF_C5505_ARM=3"

# Print exact section comparison
python3 - "$RAW" <<'PY' | tee "$RAW/section_sizes_summary.txt"
import os, sys
raw = sys.argv[1]
secs = [".text.wf_hot_be", ".text.wf_warm_be", ".text.wf_hot_fe", ".text.wf_hot_enc", ".text.unlikely."]
print(f"{'arm':8s} " + " ".join(f"{s:>16s}" for s in secs))
for arm in ["stock", "pA", "pB", "pC"]:
    m = {}
    for line in open(f"{raw}/sections_{arm}.txt"):
        parts = line.split()
        for idx, tok in enumerate(parts):
            if tok in secs and idx + 4 < len(parts):
                m[tok] = int(parts[idx + 4], 16)
    print(f"{arm:8s} " + " ".join(f"{m.get(s,0):16d}" for s in secs))
PY

# Verify distinct wf_eval_expr addresses across p0/p1040/p2096
echo "=== PLACEMENT ADDRESS VERIFICATION (wf_eval_expr) ===" | tee "$RAW/placements_nm.txt"
for arm in stock pA pB pC; do
  for P in 0 1040 2096; do
    addr=$(nm -nS "$BIN/buster-wf-cc-${arm}-p${P}" | awk '$4=="wf_eval_expr"{print $1,$2}')
    echo "${arm}-p${P}: $addr" | tee -a "$RAW/placements_nm.txt"
  done
done

# Verify 1,374/1,374 EXACT .o SHA-256 parity across ALL 7 corpora for pA, pB, pC vs stock
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
mapfile -t LUA_FILES < "$WORK/corpora/lua33.list"
mapfile -t MUSL_FILES < "$WORK/corpora/musl1336.list"
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)

TMP="/dev/shm/c5505_p2_par_$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

compile_all() {
  local arm="$1"
  local d="$TMP/$arm"
  mkdir -p "$d/lua" "$d/musl"
  local exe="$BIN/buster-wf-cc-${arm}-p0"
  taskset -c 2 "$exe" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$d/sqlite3.o"
  taskset -c 2 "$exe" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/shell.c" -o "$d/shell.o"
  taskset -c 2 "$exe" "${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$d/raddbg.o"
  taskset -c 2 "$exe" "${RADF[@]}" "$RAD/src/radbin/radbin_main.c" -o "$d/radbin.o"
  taskset -c 2 "$exe" "${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$d/lnk.o"
  (cd "$d/lua" && taskset -c 2 "$exe" "${LUAF[@]}" "${LUA_FILES[@]}")
  (cd "$d/musl" && taskset -c 2 "$exe" "${MUSLF[@]}" "${MUSL_FILES[@]}")
}

for arm in stock pA pB pC; do
  compile_all "$arm"
done

python3 - "$TMP" <<'PY' | tee "$RAW/parity_part2.txt"
import hashlib, os, sys
tmp = sys.argv[1]
def collect(arm):
    out = {}
    d = f"{tmp}/{arm}"
    for n in ["sqlite3.o", "shell.o", "raddbg.o", "radbin.o", "lnk.o"]:
        out[n] = hashlib.sha256(open(f"{d}/{n}", "rb").read()).hexdigest()
    for sub in ["lua", "musl"]:
        for fn in sorted(os.listdir(f"{d}/{sub}")):
            out[f"{sub}/{fn}"] = hashlib.sha256(open(f"{d}/{sub}/{fn}", "rb").read()).hexdigest()
    return out
base = collect("stock")
all_ok = True
for arm in ["pA", "pB", "pC"]:
    cur = collect(arm)
    assert set(cur.keys()) == set(base.keys())
    mism = [k for k in sorted(base.keys()) if base[k] != cur[k]]
    print(f"ARM {arm}: match={len(base)-len(mism)}/{len(base)} mismatch={len(mism)}")
    for k in mism[:10]:
        print(f"  DIFF {arm} {k}: stock={base[k][:16]} vs {arm}={cur[k][:16]}")
    if mism: all_ok = False
if not all_ok:
    sys.exit(1)
print("ALL_3_ARMS_1374_PARITY_PASS")
PY

echo "BUILD_VERIFY_PART2_OK"
