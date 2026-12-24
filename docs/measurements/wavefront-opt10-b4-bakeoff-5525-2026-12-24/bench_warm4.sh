#!/usr/bin/env bash
set -euo pipefail
DIR=~/buster-fast-bench/5525-antigravity
RES="$DIR/results"
OUT_TSV="$1"
DO_AUX="$2"
shift 2
PADS=("$@")

echo "=== HOLD 2 (4-EVENT WARM PADS ${PADS[*]}) START $(date -u +%FT%TZ) ==="
echo "loadavg_before: $(cat /proc/loadavg)"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10

EVENTS_CORE="cycles:u,instructions:u,branches:u,branch-misses:u"
EVENTS_AUX="cycles:u,cycles:k,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u"
echo -e "pad\tround\tcorpus\tgran\tmode\titers\tarm\tcycles_u\tinsns_u\tbranches_u\tbmiss_u\tmin_pct\twall_info" > "$OUT_TSV"

run_warm() {
  local pad="$1" round="$2" corpus="$3" gran="$4" mode="$5" iters="$6" arm="$7" bin="$8"
  shift 8
  local ptmp="$DIR/out/perf.tmp" btmp="$DIR/out/bin.tmp"
  taskset -c 2 perf stat -x, -e "$EVENTS_CORE" -o "$ptmp" -- "$bin" "$@" --iters "$iters" > "$btmp" 2>&1
  local cu iu bu bm mp info
  cu=$(awk -F, '$3~/^cycles:u/{print $1; exit}' "$ptmp")
  iu=$(awk -F, '$3~/^instructions:u/{print $1; exit}' "$ptmp")
  bu=$(awk -F, '$3~/^branches:u/{print $1; exit}' "$ptmp")
  bm=$(awk -F, '$3~/^branch-misses:u/{print $1; exit}' "$ptmp")
  mp=$(awk -F, 'NF>=5 && $5~/^[0-9.]+$/ {if(m=="" || $5+0<m+0) m=$5} END{print (m==""?"0":m)}' "$ptmp")
  info=$(tr '\n' ' ' < "$btmp" | sed 's/[[:space:]]\+/ /g')
  echo -e "${pad}\t${round}\t${corpus}\t${gran}\t${mode}\t${iters}\t${arm}\t${cu}\t${iu}\t${bu}\t${bm}\t${mp}\t${info}" >> "$OUT_TSV"
}

run_warm_aux() {
  local aux_tsv="$1" corpus="$2" gran="$3" mode="$4" iters="$5" arm="$6" bin="$7"
  shift 7
  local ptmp="$DIR/out/perf.tmp" btmp="$DIR/out/bin.tmp"
  taskset -c 2 perf stat -x, -e "$EVENTS_AUX" -o "$ptmp" -- "$bin" "$@" --iters "$iters" > "$btmp" 2>&1
  local cu ck l1i opc mp info
  cu=$(awk -F, '$3~/^cycles:u/{print $1; exit}' "$ptmp")
  ck=$(awk -F, '$3~/^cycles:k/{print $1; exit}' "$ptmp")
  l1i=$(awk -F, '$3~/instruction_cache_miss/{print $1; exit}' "$ptmp")
  opc=$(awk -F, '$3~/op_cache_miss/{print $1; exit}' "$ptmp")
  mp=$(awk -F, 'NF>=5 && $5~/^[0-9.]+$/ {if(m=="" || $5+0<m+0) m=$5} END{print (m==""?"0":m)}' "$ptmp")
  info=$(tr '\n' ' ' < "$btmp" | sed 's/[[:space:]]\+/ /g')
  echo -e "0\t0\t${corpus}\t${gran}\t${mode}\t${iters}\t${arm}\t${cu}\t${ck}\t${l1i}\t${opc}\t${mp}\t${info}" >> "$aux_tsv"
}

ORDERS=("1 2 3" "2 3 1" "3 1 2")
for pad in "${PADS[@]}"; do
  for r in 0 1 2; do
    for arm in ${ORDERS[$r]}; do
      BIN="$DIR/bin/b4_arm${arm}_p${pad}"
      for mode in encode-relax encode-only; do
        for it in 20 120; do
          run_warm "$pad" "$r" "sqlite3.wfenc" "func" "$mode" "$it" "$arm" "$BIN" --part2 "$DIR/corpus/sqlite3.wfenc" --granularity func --mode "$mode"
          run_warm "$pad" "$r" "sqlite3.wfenc" "unit" "$mode" "$it" "$arm" "$BIN" --part2 "$DIR/corpus/sqlite3.wfenc" --granularity unit --mode "$mode"
          run_warm "$pad" "$r" "sqlite3.wfo0"  "unit" "$mode" "$it" "$arm" "$BIN" --part1 "$DIR/corpus/sqlite3.wfo0"  --mode "$mode"
          run_warm "$pad" "$r" "synthetic.wfevex100" "unit" "$mode" "$it" "$arm" "$BIN" --part3 "$DIR/corpus/synthetic.wfevex" --repeat 100 --mode "$mode"
        done
        for it in 100 600; do
          run_warm "$pad" "$r" "lvm.wfenc"     "func" "$mode" "$it" "$arm" "$BIN" --part2 "$DIR/corpus/lvm.wfenc"     --granularity func --mode "$mode"
        done
        for it in 10 50; do
          run_warm "$pad" "$r" "raddbg.wfenc"  "func" "$mode" "$it" "$arm" "$BIN" --part2 "$DIR/corpus/raddbg.wfenc"  --granularity func --mode "$mode"
        done
      done
    done
  done
done

if [ "$DO_AUX" = "1" ]; then
  AUX_TSV="$RES/warm_aux_p0.tsv"
  echo -e "pad\tround\tcorpus\tgran\tmode\titers\tarm\tcycles_u\tcycles_k\tl1i_miss_u\topc_miss_u\tmin_pct\twall_info" > "$AUX_TSV"
  for arm in 1 2 3; do
    BIN="$DIR/bin/b4_arm${arm}_p0"
    for mode in encode-relax encode-only; do
      for it in 20 120; do
        run_warm_aux "$AUX_TSV" "sqlite3.wfenc" "func" "$mode" "$it" "$arm" "$BIN" --part2 "$DIR/corpus/sqlite3.wfenc" --granularity func --mode "$mode"
        run_warm_aux "$AUX_TSV" "sqlite3.wfenc" "unit" "$mode" "$it" "$arm" "$BIN" --part2 "$DIR/corpus/sqlite3.wfenc" --granularity unit --mode "$mode"
        run_warm_aux "$AUX_TSV" "sqlite3.wfo0"  "unit" "$mode" "$it" "$arm" "$BIN" --part1 "$DIR/corpus/sqlite3.wfo0"  --mode "$mode"
        run_warm_aux "$AUX_TSV" "synthetic.wfevex100" "unit" "$mode" "$it" "$arm" "$BIN" --part3 "$DIR/corpus/synthetic.wfevex" --repeat 100 --mode "$mode"
      done
      for it in 100 600; do
        run_warm_aux "$AUX_TSV" "lvm.wfenc"     "func" "$mode" "$it" "$arm" "$BIN" --part2 "$DIR/corpus/lvm.wfenc"     --granularity func --mode "$mode"
      done
      for it in 10 50; do
        run_warm_aux "$AUX_TSV" "raddbg.wfenc"  "func" "$mode" "$it" "$arm" "$BIN" --part2 "$DIR/corpus/raddbg.wfenc"  --granularity func --mode "$mode"
      done
    done
  done
fi

echo "loadavg_after: $(cat /proc/loadavg)"
echo "=== HOLD 2 (PADS ${PADS[*]}) END $(date -u +%FT%TZ) ==="
