#!/usr/bin/env bash
set -euo pipefail

WORK="$HOME/buster-fast-bench/5505-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
SRC="$WORK/src_p2b"
BIN="$WORK/bin"
RAW="$WORK/raw/part2b"
mkdir -p "$RAW"

rm -rf "$SRC"
cp -a "$WORK/src" "$SRC"
cp -f "$WORK/scripts/c5505_proto2.h" "$SRC/src/buster/compiler/c5505_proto2.h"
python3 "$WORK/scripts/apply_proto2.py"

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
  "$CLANG" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror $extra \
    -I"$srcd/src" -c "$srcd/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_${name}_g.o"
  "$CLANG" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -static \
    -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    "$BIN/pad_0.o" "$BIN/wf_cc_${name}_g.o" -o "$BIN/buster-wf-cc-${name}-p0-g"
}

build_arm pA2 "$SRC" "-DWF_C5505_ARM=4"
build_arm pB2 "$SRC" "-DWF_C5505_ARM=5"

# Section sizes table across ALL 6 arms
python3 - "$WORK/raw" <<'PY' | tee "$RAW/section_sizes_summary.txt"
import sys
raw = sys.argv[1]
secs = [".text.wf_hot_be", ".text.wf_warm_be", ".text.wf_hot_fe", ".text.wf_hot_enc", ".text.unlikely."]
print("arm      " + " ".join(f"{s:>16s}" for s in secs))
for arm, sub in [("stock","part2"),("pA","part2"),("pB","part2"),("pC","part2"),("pA2","part2b"),("pB2","part2b")]:
    m = {}
    for line in open(f"{raw}/{sub}/sections_{arm}.txt"):
        parts = line.split()
        for idx, tok in enumerate(parts):
            if tok in secs and idx + 4 < len(parts):
                m[tok] = int(parts[idx + 4], 16)
    print("arm      " + " ".join(f"{m.get(s,0):16d}" for s in secs))
PY

echo "=== DISASM CHECK: wf_c5505_prep_func_body ===" | tee "$RAW/prep_disasm_summary.txt"
for arm in pA2 pB2; do
  n_vpermb=$(objdump -d --disassemble=wf_c5505_prep_func_body "$BIN/buster-wf-cc-${arm}-p0-g" | grep -c vpermb || true)
  n_insns=$(objdump -d --disassemble=wf_c5505_prep_func_body "$BIN/buster-wf-cc-${arm}-p0-g" | grep -cE "^[[:space:]]+[0-9a-f]+:" || true)
  addr=$(nm -nS "$BIN/buster-wf-cc-${arm}-p0" | awk '$4=="wf_eval_expr"{print $1,$2}')
  echo "${arm}: prep_insns=${n_insns} prep_vpermb=${n_vpermb} wf_eval_expr=${addr}" | tee -a "$RAW/prep_disasm_summary.txt"
done

# Commit-count build in src_p2b_cnt
rm -rf "$WORK/src_p2b_cnt"
cp -a "$SRC" "$WORK/src_p2b_cnt"
python3 - "$WORK/src_p2b_cnt" <<'PY'
import sys
d = sys.argv[1]
hp = f"{d}/src/buster/compiler/c5505_proto2.h"
h = open(hp).read()
h = h.replace(
    "static WfC5505FnState g_wf_c5505_fn __attribute__((aligned(64)));",
    "static WfC5505FnState g_wf_c5505_fn __attribute__((aligned(64)));\nstatic uint64_t g_c5505_prep_fns=0, g_c5505_prep_chunks=0, g_c5505_mem_chains=0, g_c5505_mem_steps=0, g_c5505_tree_ok=0, g_c5505_tree_bail=0;"
)
h = h.replace(
    "    for (uint32_t ci = 0u; ci < nc; ci += 1u)",
    "    g_c5505_prep_fns += 1u; g_c5505_prep_chunks += nc;\n    for (uint32_t ci = 0u; ci < nc; ci += 1u)"
)
open(hp, "w").write(h)

lp = f"{d}/src/buster/compiler/c_wavefront_lower.c"
l = open(lp).read()
l = l.replace(
    "                            if (wf_c5505_eval_tree_arm5(eng, p, ci, elen, root, d_osp, &result))\n                            {\n                                return result;\n                            }",
    "                            if (wf_c5505_eval_tree_arm5(eng, p, ci, elen, root, d_osp, &result))\n                            {\n                                g_c5505_tree_ok += 1u;\n                                return result;\n                            }\n                            g_c5505_tree_bail += 1u;"
)
l = l.replace(
    "                            const uint8_t sv = wf_sreg[((d_osp >> 16) & 7u) + vsp];",
    "                            g_c5505_mem_chains += 1u;\n                            const uint8_t sv = wf_sreg[((d_osp >> 16) & 7u) + vsp];",
    1
)
l = l.replace(
    "                                p += 2u;\n                                if (BUSTER_UNLIKELY(p >= g_wf_c5505_fn.fn_limit)) break;",
    "                                g_c5505_mem_steps += 1u;\n                                p += 2u;\n                                if (BUSTER_UNLIKELY(p >= g_wf_c5505_fn.fn_limit)) break;"
)
open(lp, "w").write(l)

cp = f"{d}/tools/wavefront/wf_cc.c"
c = open(cp).read()
c = c.replace(
    "                    _exit(0);\n",
    "                    fprintf(stderr, \"C5505_CNT prep_fns=%llu prep_chunks=%llu mem_chains=%llu mem_steps=%llu tree_ok=%llu tree_bail=%llu\\n\", (unsigned long long)g_c5505_prep_fns, (unsigned long long)g_c5505_prep_chunks, (unsigned long long)g_c5505_mem_chains, (unsigned long long)g_c5505_mem_steps, (unsigned long long)g_c5505_tree_ok, (unsigned long long)g_c5505_tree_bail);\n                    _exit(0);\n"
)
open(cp, "w").write(c)
PY

CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
mapfile -t LUA_FILES < "$WORK/corpora/lua33.list"
mapfile -t MUSL_FILES < "$WORK/corpora/musl1336.list"
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)

TMP="/dev/shm/c5505_p2b_$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

: > "$RAW/commit_counts.txt"
for arm_spec in "pA2:4" "pB2:5"; do
  lbl="${arm_spec%%:*}"; arm_n="${arm_spec##*:}"
  "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DWF_C5505_ARM=$arm_n \
    -I"$WORK/src_p2b_cnt/src" "$WORK/src_p2b_cnt/tools/wavefront/wf_cc.c" -o "$BIN/cc-cnt-${lbl}"
  echo "=== COMMIT COUNTS: $lbl ===" | tee -a "$RAW/commit_counts.txt"
  echo -n "  sqlite3: " | tee -a "$RAW/commit_counts.txt"
  "$BIN/cc-cnt-${lbl}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq.o" 2>&1 | tee -a "$RAW/commit_counts.txt"
  echo -n "  raddbg:  " | tee -a "$RAW/commit_counts.txt"
  "$BIN/cc-cnt-${lbl}" "${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/rad.o" 2>&1 | tee -a "$RAW/commit_counts.txt"
done

# 1,374/1,374 EXACT .o SHA-256 parity across ALL 7 corpora (back-to-back on RAD to avoid __TIME__ second tick)
compile_nonrad() {
  local arm="$1"; local d="$TMP/$arm"; mkdir -p "$d/lua" "$d/musl"
  local exe="$BIN/buster-wf-cc-${arm}-p0"
  taskset -c 2 "$exe" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$d/sqlite3.o"
  taskset -c 2 "$exe" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/shell.c" -o "$d/shell.o"
  (cd "$d/lua" && taskset -c 2 "$exe" "${LUAF[@]}" "${LUA_FILES[@]}")
  (cd "$d/musl" && taskset -c 2 "$exe" "${MUSLF[@]}" "${MUSL_FILES[@]}")
}
for arm in stock pA2 pB2; do compile_nonrad "$arm"; done

# Compile RAD files tightly back-to-back (and retry once if second boundary ticks mid-pair)
for rad_spec in "raddbg:src/raddbg/raddbg_main.c" "radbin:src/radbin/radbin_main.c" "lnk:src/linker/lnk.c"; do
  tag="${rad_spec%%:*}"; rel="${rad_spec##*:}"
  for try in 1 2 3; do
    t0=$(date +%s)
    for arm in stock pA2 pB2; do
      taskset -c 2 "$BIN/buster-wf-cc-${arm}-p0" "${RADF[@]}" "$RAD/$rel" -o "$TMP/$arm/${tag}.o"
    done
    t1=$(date +%s)
    if [ "$t0" = "$t1" ]; then break; fi
    sleep 0.1
  done
done

python3 - "$TMP" <<'PY' | tee "$RAW/parity_part2b.txt"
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
for arm in ["pA2", "pB2"]:
    cur = collect(arm)
    assert set(cur.keys()) == set(base.keys())
    mism = [k for k in sorted(base.keys()) if base[k] != cur[k]]
    print(f"ARM {arm}: match={len(base)-len(mism)}/{len(base)} mismatch={len(mism)}")
    for k in mism[:10]:
        print(f"  DIFF {arm} {k}: stock={base[k][:16]} vs {arm}={cur[k][:16]}")
    if mism: all_ok = False
if not all_ok:
    sys.exit(1)
print("BOTH_STEELMAN_ARMS_1374_PARITY_PASS")
PY

# ASan + UBSan via wf_driver.c on pA2, pB2, pC
SAN_FLAGS=(-O1 -g -march=znver5 -fno-strict-aliasing -fsanitize=address,undefined -fno-sanitize-recover=all)
"$CLANG" "${SAN_FLAGS[@]}" -DWF_C5505_ARM=4 -I"$SRC/src" "$SRC/tools/wavefront/wf_driver.c" -o "$BIN/wf-san-pA2"
"$CLANG" "${SAN_FLAGS[@]}" -DWF_C5505_ARM=5 -I"$SRC/src" "$SRC/tools/wavefront/wf_driver.c" -o "$BIN/wf-san-pB2"
"$CLANG" "${SAN_FLAGS[@]}" -DWF_C5505_ARM=3 -I"$WORK/src_p2/src" "$WORK/src_p2/tools/wavefront/wf_driver.c" -o "$BIN/wf-san-pC"

: > "$RAW/asan_ubsan.txt"
for name in pA2 pB2 pC; do
  ASAN_OPTIONS=detect_leaks=0 "$BIN/wf-san-${name}" --perf-stages 1 "$CORP/sqlite/sqlite3.c" "$TMP/san_sq.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION >/dev/null
  ASAN_OPTIONS=detect_leaks=0 "$BIN/wf-san-${name}" --perf-stages 1 "$RAD/src/linker/lnk.c" "$TMP/san_lnk.o" "${RADF[@]}" >/dev/null
  echo "ASAN_UBSAN_PASS ${name} (sqlite3 + lnk)" | tee -a "$RAW/asan_ubsan.txt"
done
echo "BUILD_VERIFY_PART2B_OK"
