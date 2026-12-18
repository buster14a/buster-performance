#!/usr/bin/env bash
set -euo pipefail
CORPUS="$1"
DIR="$HOME/buster-fast-bench/census-5484-v4b-stream-entropy"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
STAGED="$HOME/buster-fast-bench/census-5254-5282-5289/corpora"
RAD="$STAGED/rad/raddebugger"
HDR="$STAGED/rad/headers"
mapfile -t LUA_FILES < "$STAGED/lua33.list"
mapfile -t MUSL_FILES < "$STAGED/musl1336.list"
RADF=(-D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -I"$HDR/system")

BIN="$DIR/bin/buster-wf-stock-g"
OUT="$DIR/out/hw_stock/${CORPUS}"
TMP="/dev/shm/wf5484_v4b_hw_${CORPUS}"
rm -rf "$TMP" "$OUT"
mkdir -p "$TMP" "$OUT"
trap 'rm -rf "$TMP"' EXIT

HAS_STAGES=1
case "$CORPUS" in
  sqlite3)
    STG_CMD=("$BIN" --perf-stages 5 "$CORP/sqlite/sqlite3.c" "$TMP/out.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
    IBS_REPS=400; LBR_REPS=80; STAT_REPS=10
    IBS_CMD=("$BIN" --bench-warm "$IBS_REPS" "$CORP/sqlite/sqlite3.c" "$TMP/out.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
    LBR_CMD=("$BIN" --bench-warm "$LBR_REPS" "$CORP/sqlite/sqlite3.c" "$TMP/out.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
    STAT_CMD=("$BIN" --bench-warm "$STAT_REPS" "$CORP/sqlite/sqlite3.c" "$TMP/out.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
    ;;
  shell)
    STG_CMD=("$BIN" --perf-stages 5 "$CORP/sqlite/shell.c" "$TMP/out.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite")
    IBS_REPS=400; LBR_REPS=100; STAT_REPS=15
    IBS_CMD=("$BIN" --bench-warm "$IBS_REPS" "$CORP/sqlite/shell.c" "$TMP/out.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite")
    LBR_CMD=("$BIN" --bench-warm "$LBR_REPS" "$CORP/sqlite/shell.c" "$TMP/out.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite")
    STAT_CMD=("$BIN" --bench-warm "$STAT_REPS" "$CORP/sqlite/shell.c" "$TMP/out.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite")
    ;;
  raddbg)
    STG_CMD=("$BIN" --perf-stages 5 "$RAD/src/raddbg/raddbg_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"")
    IBS_REPS=160; LBR_REPS=30; STAT_REPS=5
    IBS_CMD=("$BIN" --bench-warm "$IBS_REPS" "$RAD/src/raddbg/raddbg_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"")
    LBR_CMD=("$BIN" --bench-warm "$LBR_REPS" "$RAD/src/raddbg/raddbg_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"")
    STAT_CMD=("$BIN" --bench-warm "$STAT_REPS" "$RAD/src/raddbg/raddbg_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"")
    ;;
  radbin)
    STG_CMD=("$BIN" --perf-stages 5 "$RAD/src/radbin/radbin_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\"")
    IBS_REPS=300; LBR_REPS=60; STAT_REPS=10
    IBS_CMD=("$BIN" --bench-warm "$IBS_REPS" "$RAD/src/radbin/radbin_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\"")
    LBR_CMD=("$BIN" --bench-warm "$LBR_REPS" "$RAD/src/radbin/radbin_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\"")
    STAT_CMD=("$BIN" --bench-warm "$STAT_REPS" "$RAD/src/radbin/radbin_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\"")
    ;;
  lnk)
    STG_CMD=("$BIN" --perf-stages 5 "$RAD/src/linker/lnk.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\"")
    IBS_REPS=250; LBR_REPS=50; STAT_REPS=10
    IBS_CMD=("$BIN" --bench-warm "$IBS_REPS" "$RAD/src/linker/lnk.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\"")
    LBR_CMD=("$BIN" --bench-warm "$LBR_REPS" "$RAD/src/linker/lnk.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\"")
    STAT_CMD=("$BIN" --bench-warm "$STAT_REPS" "$RAD/src/linker/lnk.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\"")
    ;;
  lua)
    HAS_STAGES=0; IBS_REPS=300; LBR_REPS=60; STAT_REPS=10
    IBS_CMD=("$BIN" --bench-batch "$IBS_REPS" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -- "${LUA_FILES[@]}")
    LBR_CMD=("$BIN" --bench-batch "$LBR_REPS" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -- "${LUA_FILES[@]}")
    STAT_CMD=("$BIN" --bench-batch "$STAT_REPS" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -- "${LUA_FILES[@]}")
    ;;
  musl)
    HAS_STAGES=0; IBS_REPS=100; LBR_REPS=25; STAT_REPS=5
    MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include")
    IBS_CMD=("$BIN" --bench-batch "$IBS_REPS" "${MF[@]}" -- "${MUSL_FILES[@]}")
    LBR_CMD=("$BIN" --bench-batch "$LBR_REPS" "${MF[@]}" -- "${MUSL_FILES[@]}")
    STAT_CMD=("$BIN" --bench-batch "$STAT_REPS" "${MF[@]}" -- "${MUSL_FILES[@]}")
    ;;
  *) echo "unknown corpus: $CORPUS" >&2; exit 2 ;;
esac

# Hold 1: --perf-stages (if single TU) + warm 4-PMC perf stat -j (100.00% running share)
EXCLUSIVE_OWNER="agy-5484-v4b" \
EXCLUSIVE_TITLE="Wavefront #5484 V4-B perf-stages + warm 4-PMC ($CORPUS)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5484" \
~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  CORPUS="$1"; OUT="$2"; HAS_STAGES="$3"; shift 3
  {
    echo "=== BEFORE stages+stat $(date -u +%Y-%m-%dT%H:%M:%SZ) corpus=$CORPUS ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } > "$OUT/meta_stat.txt"
  # split on :::
  STG=(); STAT=(); cur=0
  for a in "$@"; do
    if [ "$a" = ":::" ]; then cur=1; continue; fi
    if [ "$cur" = "0" ]; then STG+=("$a"); else STAT+=("$a"); fi
  done
  if [ "$HAS_STAGES" = "1" ]; then
    taskset -c 2 "${STG[@]}" > "$OUT/perf_stages.txt" 2>&1
  fi
  taskset -c 2 perf stat -j -e cycles:u,instructions:u,branches:u,branch-misses:u \
    -- "${STAT[@]}" > "$OUT/warm_stat.out" 2> "$OUT/warm_stat.json"
  {
    echo "=== AFTER stages+stat $(date -u +%Y-%m-%dT%H:%M:%SZ) corpus=$CORPUS ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } >> "$OUT/meta_stat.txt"
' _ "$CORPUS" "$OUT" "$HAS_STAGES" "${STG_CMD[@]:-}" ":::" "${STAT_CMD[@]}"

# Hold 2: Zero-skid LBR (ex_ret_brn_misp:u -c 2003, THROTTLE=0)
EXCLUSIVE_OWNER="agy-5484-v4b" \
EXCLUSIVE_TITLE="Wavefront #5484 V4-B zero-skid LBR ($CORPUS)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5484" \
~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  OUT="$1"; TMP="$2"; shift 2
  {
    echo "=== BEFORE lbr $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } > "$OUT/meta_lbr.txt"
  taskset -c 2 perf record -q -b -e ex_ret_brn_misp:u -c 2003 -o "$TMP/lbr.data" -- "$@" >/dev/null
  {
    echo "=== AFTER lbr $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } >> "$OUT/meta_lbr.txt"
' _ "$OUT" "$TMP" "${LBR_CMD[@]}"

TH_LBR=$(perf report -D -i "$TMP/lbr.data" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
printf "THROTTLE\t%s\tlbr_ex_ret_brn_misp:u\t%s\n" "$CORPUS" "$TH_LBR" > "$OUT/throttle.tsv"
if [ "$TH_LBR" != "0" ]; then echo "ERROR LBR throttle=$TH_LBR on $CORPUS" >&2; exit 1; fi
perf script -F brstack -i "$TMP/lbr.data" 2>/dev/null | \
  awk 'BEGIN{print "pc\ttop_misp\tall_misp\tall_taken"} {found=0; for(i=1;i<=NF;i++){n=split($i,a,"/"); if(n>=3){tot[a[1]]++; if(a[3]=="M"){allm[a[1]]++; if(!found){topm[a[1]]++; found=1}}}}} END{for(k in allm) printf "%s\t%d\t%d\t%d\n", k, topm[k]+0, allm[k]+0, tot[k]+0}' | \
  (read -r h; echo "$h"; sort -t$'\t' -k2,2nr -k3,3nr) > "$OUT/lbr_misp_pcs.tsv"
rm -f "$TMP/lbr.data"

# Hold 3: Zero-skid IBS Op (ibs_op/cnt_ctl=1/ -c 400000, THROTTLE=0)
EXCLUSIVE_OWNER="agy-5484-v4b" \
EXCLUSIVE_TITLE="Wavefront #5484 V4-B zero-skid IBS Op -c 400000 ($CORPUS)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5484" \
~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  OUT="$1"; TMP="$2"; shift 2
  {
    echo "=== BEFORE ibs $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } > "$OUT/meta_ibs.txt"
  taskset -c 2 perf record -q --raw-samples -e ibs_op/cnt_ctl=1/ -c 400000 -o "$TMP/ibs.data" -- "$@" >/dev/null
  {
    echo "=== AFTER ibs $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  } >> "$OUT/meta_ibs.txt"
' _ "$OUT" "$TMP" "${IBS_CMD[@]}"

TH_IBS=$(perf report -D -i "$TMP/ibs.data" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
printf "THROTTLE\t%s\tibs_op_cnt_ctl1_400k\t%s\n" "$CORPUS" "$TH_IBS" >> "$OUT/throttle.tsv"
if [ "$TH_IBS" != "0" ]; then echo "ERROR IBS throttle=$TH_IBS on $CORPUS" >&2; exit 1; fi
perf report -D -i "$TMP/ibs.data" 2>/dev/null | python3 "$DIR/scripts/parse_ibs_op_v4b.py" "$BIN" "$OUT/ibs_op_pcs.tsv"
rm -f "$TMP/ibs.data"
echo "DONE HW_BASELINE $CORPUS (LBR_TH=$TH_LBR IBS_TH=$TH_IBS)"
