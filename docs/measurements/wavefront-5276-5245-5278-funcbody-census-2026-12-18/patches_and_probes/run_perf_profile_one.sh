#!/usr/bin/env bash
set -euo pipefail
CORPUS="$1"
VARIANT="${2:-stock}" # stock or cmov
DIR="$HOME/buster-fast-bench/census-5276-5245-5278-funcbody"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
STAGED="$HOME/buster-fast-bench/census-5254-5282-5289/corpora"
RAD="$STAGED/rad/raddebugger"
HDR="$STAGED/rad/headers"
mapfile -t LUA_FILES < "$STAGED/lua33.list"
mapfile -t MUSL_FILES < "$STAGED/musl1336.list"
RADF=(-D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -I"$HDR/system")

BIN="$DIR/bin/buster-wf-${VARIANT}-g"
OUT="$DIR/out/perf_${VARIANT}/${CORPUS}"
TMP="/dev/shm/wf_perf_${VARIANT}_${CORPUS}"
rm -rf "$TMP" "$OUT"
mkdir -p "$TMP" "$OUT"
trap 'rm -rf "$TMP"' EXIT

# Choose warm/batch repetitions so every corpus has plenty of samples while finishing in ~1-3s per pass
case "$CORPUS" in
  sqlite3)
    REPS=40
    CMD=("$BIN" --bench-warm "$REPS" "$CORP/sqlite/sqlite3.c" "$TMP/out.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
    STAT_CMD=("$BIN" --bench-warm 10 "$CORP/sqlite/sqlite3.c" "$TMP/out.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
    STAT_REPS=10
    ;;
  raddbg)
    REPS=12
    CMD=("$BIN" --bench-warm "$REPS" "$RAD/src/raddbg/raddbg_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"")
    STAT_CMD=("$BIN" --bench-warm 4 "$RAD/src/raddbg/raddbg_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"")
    STAT_REPS=4
    ;;
  radbin)
    REPS=30
    CMD=("$BIN" --bench-warm "$REPS" "$RAD/src/radbin/radbin_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\"")
    STAT_CMD=("$BIN" --bench-warm 8 "$RAD/src/radbin/radbin_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\"")
    STAT_REPS=8
    ;;
  lnk)
    REPS=25
    CMD=("$BIN" --bench-warm "$REPS" "$RAD/src/linker/lnk.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\"")
    STAT_CMD=("$BIN" --bench-warm 8 "$RAD/src/linker/lnk.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\"")
    STAT_REPS=8
    ;;
  lua)
    REPS=35
    CMD=("$BIN" --bench-batch "$REPS" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -- "${LUA_FILES[@]}")
    STAT_CMD=("$BIN" --bench-batch 10 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -- "${LUA_FILES[@]}")
    STAT_REPS=10
    ;;
  musl)
    REPS=12
    CMD=("$BIN" --bench-batch "$REPS" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
      -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" \
      -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" \
      -I"$CORP/libc/musl/include" -- "${MUSL_FILES[@]}")
    STAT_CMD=("$BIN" --bench-batch 4 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
      -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" \
      -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" \
      -I"$CORP/libc/musl/include" -- "${MUSL_FILES[@]}")
    STAT_REPS=4
    ;;
  *) echo "unknown corpus: $CORPUS" >&2; exit 2 ;;
esac

{
  echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) variant=$VARIANT corpus=$CORPUS reps=$REPS ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "$OUT/meta.txt"

# 1. Exact non-multiplexed 4-PMC perf stat (<=4 PMCs, check 100.00% running share)
taskset -c 2 perf stat -j -e cycles:u,instructions:u,branches:u,branch-misses:u \
  -- "${STAT_CMD[@]}" > "$OUT/stat_stdout.txt" 2> "$OUT/perf_stat.json"
echo "STAT_REPS=$STAT_REPS" >> "$OUT/meta.txt"

check_throttle() {
  local label="$1" df="$2"
  local th
  th=$(perf report -D -i "$df" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
  echo "THROTTLE\t${CORPUS}\t${VARIANT}\t${label}\t${th}" >> "$OUT/throttle.tsv"
  if [ "$th" != "0" ]; then
    echo "ERROR: PERF_RECORD_THROTTLE=$th on $CORPUS $VARIANT $label!" >&2
    exit 1
  fi
}

# 2. Uninstrumented perf record -e branch-misses:u (fixed period -> throttle=0)
taskset -c 2 perf record -q -e branch-misses:u -c 2003 -o "$TMP/bmiss.data" -- "${CMD[@]}" >/dev/null
check_throttle "branch-misses:u" "$TMP/bmiss.data"
perf report --stdio --no-children --percent-limit 0.05 -i "$TMP/bmiss.data" > "$OUT/report_bmiss.txt" 2>/dev/null || true
perf annotate --stdio -s wf_lower_function_body_fast -i "$TMP/bmiss.data" > "$OUT/annotate_bmiss_fb.txt" 2>/dev/null || true
perf annotate --stdio -s wf_eval_expr -i "$TMP/bmiss.data" > "$OUT/annotate_bmiss_eval_expr.txt" 2>/dev/null || true
perf annotate --stdio -s wf_eval_direct_call_hot -i "$TMP/bmiss.data" > "$OUT/annotate_bmiss_direct_call.txt" 2>/dev/null || true

# 3. Uninstrumented perf record -e cycles:u (fixed period -> throttle=0)
taskset -c 2 perf record -q -e cycles:u -c 100003 -o "$TMP/cycles.data" -- "${CMD[@]}" >/dev/null
check_throttle "cycles:u" "$TMP/cycles.data"
perf report --stdio --no-children --percent-limit 0.02 -i "$TMP/cycles.data" > "$OUT/report_cycles_self.txt" 2>/dev/null || true
perf annotate --stdio -s wf_lower_function_body_fast -i "$TMP/cycles.data" > "$OUT/annotate_cycles_fb.txt" 2>/dev/null || true

# 4. Uninstrumented cycles:u with LBR callgraph for inclusive cycles (Part C1/C2, stock only)
if [ "$VARIANT" = "stock" ]; then
  if taskset -c 2 perf record -q --call-graph lbr -e cycles:u -c 100003 -o "$TMP/cycles_cg.data" -- "${CMD[@]}" >/dev/null 2>&1; then
    check_throttle "cycles:u_lbr_cg" "$TMP/cycles_cg.data"
    perf report --stdio --children --percent-limit 0.02 -i "$TMP/cycles_cg.data" > "$OUT/report_cycles_children.txt" 2>/dev/null || true
  else
    taskset -c 2 perf record -q --call-graph dwarf,8192 -e cycles:u -c 200003 -o "$TMP/cycles_cg.data" -- "${CMD[@]}" >/dev/null
    check_throttle "cycles:u_dwarf_cg" "$TMP/cycles_cg.data"
    perf report --stdio --children --percent-limit 0.02 -i "$TMP/cycles_cg.data" > "$OUT/report_cycles_children.txt" 2>/dev/null || true
  fi
fi

# 5. Zero-skid LBR on ex_ret_brn_misp:u (exact triggering topM + allM taken mispredict PCs!)
taskset -c 2 perf record -q -b -e ex_ret_brn_misp:u -c 2003 -o "$TMP/lbr_misp.data" -- "${CMD[@]}" >/dev/null
check_throttle "lbr_ex_ret_brn_misp:u" "$TMP/lbr_misp.data"
perf script -F brstack -i "$TMP/lbr_misp.data" 2>/dev/null | \
  awk 'BEGIN{print "pc\ttop_misp\tall_misp\tall_taken"} {found=0; for(i=1;i<=NF;i++){n=split($i,a,"/"); if(n>=3){tot[a[1]]++; if(a[3]=="M"){allm[a[1]]++; if(!found){topm[a[1]]++; found=1}}}}} END{for(k in allm) printf "%s\t%d\t%d\t%d\n", k, topm[k]+0, allm[k]+0, tot[k]+0}' | \
  (read -r h; echo "$h"; sort -t$'\t' -k2,2nr -k3,3nr) > "$OUT/lbr_misp_pcs.tsv"

# 6. Zero-skid IBS Op (taken + not-taken exact IbsOpRip & OpBrnMisp, with macro-op fusion normalization!)
taskset -c 2 perf record -q --raw-samples -e ibs_op/cnt_ctl=1/ -c 10007 -o "$TMP/ibs_op.data" -- "${CMD[@]}" >/dev/null
check_throttle "ibs_op" "$TMP/ibs_op.data"
perf report -D -i "$TMP/ibs_op.data" 2>/dev/null | python3 - "$BIN" "$OUT/ibs_op_pcs.tsv" <<'PY'
import bisect, re, subprocess, sys
bin_path, out_path = sys.argv[1], sys.argv[2]
dis_out = subprocess.check_output(["objdump", "-d", "--no-show-raw-insn", bin_path], text=True)
asm_addrs = []
asm_by_addr = {}
for line in dis_out.splitlines():
    m = re.match(r'\s+([0-9a-f]+):\s+(.*)', line)
    if m:
        a = int(m.group(1), 16)
        asm_addrs.append(a)
        asm_by_addr[a] = m.group(2).strip()
BRANCH_RE = re.compile(r'^(j[a-z]+|call|ret|loop|bnd\s+j|notrack\s+j)')
def norm_pc(a):
    ins = asm_by_addr.get(a, "")
    if BRANCH_RE.match(ins):
        return a
    i = bisect.bisect_right(asm_addrs, a)
    if i < len(asm_addrs) and asm_addrs[i] - a <= 12:
        nxt = asm_addrs[i]
        if BRANCH_RE.match(asm_by_addr.get(nxt, "")):
            return nxt
    return a

tot = {}
br_ret = {}
br_misp = {}
br_misp_t = {}
br_misp_nt = {}
cur_rip = None
for line in sys.stdin:
    if line.startswith("IbsOpRip:"):
        cur_rip = int(line.split()[1], 16)
    elif line.startswith("ibs_op_data:") and cur_rip is not None:
        if 0x400000 <= cur_rip < 0x800000:
            tot[cur_rip] = tot.get(cur_rip, 0) + 1
            if "BrnRet 1" in line:
                npc = norm_pc(cur_rip)
                br_ret[npc] = br_ret.get(npc, 0) + 1
                if "OpBrnMisp 1" in line:
                    br_misp[npc] = br_misp.get(npc, 0) + 1
                    if "OpBrnTaken 1" in line:
                        br_misp_t[npc] = br_misp_t.get(npc, 0) + 1
                    else:
                        br_misp_nt[npc] = br_misp_nt.get(npc, 0) + 1
        cur_rip = None
all_pcs = set(tot.keys()) | set(br_ret.keys()) | set(br_misp.keys())
with open(out_path, "w") as f:
    f.write("pc\tibs_tot\tbr_ret\tbr_misp\tbr_misp_taken\tbr_misp_nt\n")
    for pc in sorted(all_pcs, key=lambda x: (-br_misp.get(x, 0), -tot.get(x, 0))):
        f.write(f"0x{pc:x}\t{tot.get(pc,0)}\t{br_ret.get(pc,0)}\t{br_misp.get(pc,0)}\t{br_misp_t.get(pc,0)}\t{br_misp_nt.get(pc,0)}\n")
PY

{
  echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$OUT/meta.txt"

cat "$OUT/throttle.tsv"
echo "DONE perf_${VARIANT} ${CORPUS}"
