#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/census-5491-fb-semantic-bmiss"
EXP="$WORK/exp_mopt"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
mapfile -t LUA_FILES < "$WORK/corpora/lua33.list"
mapfile -t MUSL_FILES < "$WORK/corpora/musl1336.list"

RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)

MODE="${1:-build}"

if [[ "$MODE" == "build" ]]; then
  rm -rf "$EXP"
  mkdir -p "$EXP/bin/stock" "$EXP/bin/mopt" "$EXP/out"
  cp -a "$WORK/src" "$EXP/src_mopt"
  python3 "$WORK/scripts/apply_mopt.py" "$EXP/src_mopt/src/buster/compiler/c_wavefront_lower.c"

  for tag in stock mopt; do
    if [[ "$tag" == "stock" ]]; then S="$WORK/src"; else S="$EXP/src_mopt"; fi
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
      -I"$S/src" -c "$S/tools/wavefront/wf_cc.c" -o "$EXP/bin/$tag/wf_cc.o"
    for pad in 0 1040 2096; do
      "$CLANG" -O2 -c -DWF_PAD_BYTES=$pad "$S/tools/wavefront/wf_pad.c" -o "$EXP/bin/$tag/pad_${pad}.o"
      "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
        "$EXP/bin/$tag/pad_${pad}.o" "$EXP/bin/$tag/wf_cc.o" -o "$EXP/bin/$tag/cc-p${pad}"
    done
    echo "=== SECTION SIZES: $tag ===" | tee -a "$EXP/out/section_diff.txt"
    readelf -SW "$EXP/bin/$tag/wf_cc.o" | grep -E "wf_hot_be|wf_warm_be|unlikely" | tee -a "$EXP/out/section_diff.txt"
  done

  # Exact .o SHA-256 parity across ALL 5 corpora (1,372 objects!)
  TMP="/dev/shm/c5491_mopt_par_$$"
  mkdir -p "$TMP/stock/lua" "$TMP/stock/musl" "$TMP/mopt/lua" "$TMP/mopt/musl"
  trap 'rm -rf "$TMP"' EXIT
  for tag in stock mopt; do
    B="$EXP/bin/$tag/cc-p0"
    (cd "$TMP/$tag" && "$B" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/$tag/sqlite3.o")
    (cd "$TMP/$tag" && "$B" "${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/$tag/raddbg.o")
    (cd "$TMP/$tag" && "$B" "${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/$tag/lnk.o")
    (cd "$TMP/$tag/lua" && "$B" "${LUAF[@]}" "${LUA_FILES[@]}")
    (cd "$TMP/$tag/musl" && "$B" "${MUSLF[@]}" "${MUSL_FILES[@]}")
    (cd "$TMP/$tag" && find . -name '*.o' | sort | xargs sha256sum) > "$EXP/out/sha256_${tag}.txt"
  done
  diff -u "$EXP/out/sha256_stock.txt" "$EXP/out/sha256_mopt.txt"
  echo "PARITY_VERIFIED: $(wc -l < "$EXP/out/sha256_stock.txt")/1372 BYTE-IDENTICAL .o FILES!" | tee "$EXP/out/parity.txt"
  exit 0
fi

if [[ "$MODE" == "bench" ]]; then
  TMP="/dev/shm/c5491_mopt_bench_$$"
  mkdir -p "$TMP/lua" "$TMP/musl"
  trap 'rm -rf "$TMP"' EXIT

  {
    echo "=== PRE-RUN LOAD $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } > "$EXP/out/bench_load.txt"

  bench_corpus() {
    local name="$1"; local rundir="$2"; local reps="$3"; shift 3
    for pad in 0 1040 2096; do
      for tag in stock mopt; do
        local B="$EXP/bin/$tag/cc-p${pad}"
        local cmdf="$TMP/cmd_${name}_${tag}_p${pad}.txt"
        { echo "@dir=$rundir"; echo "$B"; printf '%s\n' "$@"; } > "$cmdf"
        (cd "$rundir" && taskset -c 2 "$B" "$@")
        taskset -c 15 "$WORK/bin/parrun" "$reps" 2 "$cmdf" > "$EXP/out/${name}_${tag}_p${pad}_wall.txt"
        (cd "$rundir" && taskset -c 2 perf stat -j -r "$reps" -e cycles:u,cycles:k,instructions:u,branch-misses:u -o "$EXP/out/${name}_${tag}_p${pad}_stat.json" -- "$B" "$@")
      done
    done
  }

  bench_corpus sqlite3  "$TMP"       9 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq.o"
  bench_corpus raddbg   "$TMP"       5 "${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/rad.o"
  bench_corpus musl1336 "$TMP/musl"  5 "${MUSLF[@]}" "${MUSL_FILES[@]}"

  python3 - <<'PY' > "$EXP/out/ab_summary.tsv"
import glob, json, os, re, sys
exp = os.path.expanduser("~/buster-fast-bench/census-5491-fb-semantic-bmiss/exp_mopt/out")
bad = 0
for p in glob.glob(f"{exp}/*_stat.json"):
    for line in open(p):
        line = line.strip()
        if not line: continue
        o = json.loads(line)
        if "pcnt-running" in o and float(o["pcnt-running"]) != 100.0:
            bad += 1
assert bad == 0, f"MUX FAIL bad={bad}"
print("corpus\tpad\tstock_ms\tmopt_ms\td_ms_pct\tstock_cycu_M\tmopt_cycu_M\td_cycu_M\tstock_ins_M\tmopt_ins_M\td_ins_M\tstock_bm_K\tmopt_bm_K\td_bm_K")
for c in ["sqlite3", "raddbg", "musl1336"]:
    for pad in [0, 1040, 2096]:
        vals = {}
        for tag in ["stock", "mopt"]:
            wtxt = open(f"{exp}/{c}_{tag}_p{pad}_wall.txt").read()
            ms = float(re.search(r"wall median\s+([0-9.]+)\s+ms", wtxt).group(1))
            ev = {}
            for line in open(f"{exp}/{c}_{tag}_p{pad}_stat.json"):
                line = line.strip()
                if not line: continue
                o = json.loads(line)
                if "event" in o and "counter-value" in o:
                    ev[o["event"]] = float(o["counter-value"])
            vals[tag] = (ms, ev["cycles:u"]/1e6, ev["instructions:u"]/1e6, ev["branch-misses:u"]/1e3)
        s, m = vals["stock"], vals["mopt"]
        print(f"{c}\t{pad}\t{s[0]:.3f}\t{m[0]:.3f}\t{100*(m[0]-s[0])/s[0]:+.2f}%\t"
              f"{s[1]:.3f}\t{m[1]:.3f}\t{m[1]-s[1]:+.3f}\t"
              f"{s[2]:.3f}\t{m[2]:.3f}\t{m[2]-s[2]:+.3f}\t"
              f"{s[3]:.2f}\t{m[3]:.2f}\t{m[3]-s[3]:+.2f}")
PY
  cat "$EXP/out/ab_summary.tsv"
  {
    echo "=== POST-RUN LOAD $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } >> "$EXP/out/bench_load.txt"
  echo "MOPT_BENCH_DONE"
fi
