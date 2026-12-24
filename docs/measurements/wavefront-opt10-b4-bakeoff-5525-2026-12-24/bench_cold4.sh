#!/usr/bin/env bash
set -euo pipefail
DIR=~/buster-fast-bench/5525-antigravity
RES="$DIR/results"
echo "=== HOLD 1 (4-EVENT NON-MULTIPLEXED COLD) START $(date -u +%FT%TZ) ==="
echo "loadavg_before: $(cat /proc/loadavg)"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10

EVENTS_CORE="cycles:u,instructions:u,branches:u,branch-misses:u"
EVENTS_AUX="cycles:u,cycles:k,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u"
CORE_TSV="$RES/cold_core.tsv"
AUX_TSV="$RES/cold_aux.tsv"
echo -e "round\tcorpus\tgran\tmode\tarm\tcycles_u\tinsns_u\tbranches_u\tbmiss_u\tmin_pct\twall_info" > "$CORE_TSV"
echo -e "round\tcorpus\tgran\tmode\tarm\tcycles_u\tcycles_k\tl1i_miss_u\topc_miss_u\tmin_pct\twall_info" > "$AUX_TSV"

run_core() {
  local round="$1" corpus="$2" gran="$3" mode="$4" arm="$5" bin="$6"
  shift 6
  local ptmp="$DIR/out/perf.tmp" btmp="$DIR/out/bin.tmp"
  taskset -c 2 perf stat -x, -e "$EVENTS_CORE" -o "$ptmp" -- "$bin" "$@" > "$btmp" 2>&1
  local cu iu bu bm mp info
  cu=$(awk -F, '$3~/^cycles:u/{print $1; exit}' "$ptmp")
  iu=$(awk -F, '$3~/^instructions:u/{print $1; exit}' "$ptmp")
  bu=$(awk -F, '$3~/^branches:u/{print $1; exit}' "$ptmp")
  bm=$(awk -F, '$3~/^branch-misses:u/{print $1; exit}' "$ptmp")
  mp=$(awk -F, 'NF>=5 && $5~/^[0-9.]+$/ {if(m=="" || $5+0<m+0) m=$5} END{print (m==""?"0":m)}' "$ptmp")
  info=$(tr '\n' ' ' < "$btmp" | sed 's/[[:space:]]\+/ /g')
  echo -e "${round}\t${corpus}\t${gran}\t${mode}\t${arm}\t${cu}\t${iu}\t${bu}\t${bm}\t${mp}\t${info}" >> "$CORE_TSV"
}

run_aux() {
  local round="$1" corpus="$2" gran="$3" mode="$4" arm="$5" bin="$6"
  shift 6
  local ptmp="$DIR/out/perf.tmp" btmp="$DIR/out/bin.tmp"
  taskset -c 2 perf stat -x, -e "$EVENTS_AUX" -o "$ptmp" -- "$bin" "$@" > "$btmp" 2>&1
  local cu ck l1i opc mp info
  cu=$(awk -F, '$3~/^cycles:u/{print $1; exit}' "$ptmp")
  ck=$(awk -F, '$3~/^cycles:k/{print $1; exit}' "$ptmp")
  l1i=$(awk -F, '$3~/instruction_cache_miss/{print $1; exit}' "$ptmp")
  opc=$(awk -F, '$3~/op_cache_miss/{print $1; exit}' "$ptmp")
  mp=$(awk -F, 'NF>=5 && $5~/^[0-9.]+$/ {if(m=="" || $5+0<m+0) m=$5} END{print (m==""?"0":m)}' "$ptmp")
  info=$(tr '\n' ' ' < "$btmp" | sed 's/[[:space:]]\+/ /g')
  echo -e "${round}\t${corpus}\t${gran}\t${mode}\t${arm}\t${cu}\t${ck}\t${l1i}\t${opc}\t${mp}\t${info}" >> "$AUX_TSV"
}

ORDERS=("1 2 3" "2 3 1" "3 1 2" "1 3 2" "2 1 3")
for r in 0 1 2 3 4; do
  for arm in ${ORDERS[$r]}; do
    BIN="$DIR/bin/b4_arm${arm}_p0"
    for mode in setup-only encode-only encode-relax; do
      run_core "$r" "sqlite3.wfenc" "func" "$mode" "$arm" "$BIN" --part2 "$DIR/corpus/sqlite3.wfenc" --granularity func --mode "$mode" --iters 1
      run_core "$r" "sqlite3.wfenc" "unit" "$mode" "$arm" "$BIN" --part2 "$DIR/corpus/sqlite3.wfenc" --granularity unit --mode "$mode" --iters 1
      run_core "$r" "lvm.wfenc"     "func" "$mode" "$arm" "$BIN" --part2 "$DIR/corpus/lvm.wfenc"     --granularity func --mode "$mode" --iters 1
      run_core "$r" "raddbg.wfenc"  "func" "$mode" "$arm" "$BIN" --part2 "$DIR/corpus/raddbg.wfenc"  --granularity func --mode "$mode" --iters 1
      run_core "$r" "sqlite3.wfo0"  "unit" "$mode" "$arm" "$BIN" --part1 "$DIR/corpus/sqlite3.wfo0"  --mode "$mode" --iters 1
      run_core "$r" "synthetic.wfevex100" "unit" "$mode" "$arm" "$BIN" --part3 "$DIR/corpus/synthetic.wfevex" --repeat 100 --mode "$mode" --iters 1
    done
  done
done

for r in 0 1 2; do
  for arm in ${ORDERS[$r]}; do
    BIN="$DIR/bin/b4_arm${arm}_p0"
    for mode in setup-only encode-only encode-relax; do
      run_aux "$r" "sqlite3.wfenc" "func" "$mode" "$arm" "$BIN" --part2 "$DIR/corpus/sqlite3.wfenc" --granularity func --mode "$mode" --iters 1
      run_aux "$r" "sqlite3.wfenc" "unit" "$mode" "$arm" "$BIN" --part2 "$DIR/corpus/sqlite3.wfenc" --granularity unit --mode "$mode" --iters 1
      run_aux "$r" "lvm.wfenc"     "func" "$mode" "$arm" "$BIN" --part2 "$DIR/corpus/lvm.wfenc"     --granularity func --mode "$mode" --iters 1
      run_aux "$r" "raddbg.wfenc"  "func" "$mode" "$arm" "$BIN" --part2 "$DIR/corpus/raddbg.wfenc"  --granularity func --mode "$mode" --iters 1
      run_aux "$r" "sqlite3.wfo0"  "unit" "$mode" "$arm" "$BIN" --part1 "$DIR/corpus/sqlite3.wfo0"  --mode "$mode" --iters 1
      run_aux "$r" "synthetic.wfevex100" "unit" "$mode" "$arm" "$BIN" --part3 "$DIR/corpus/synthetic.wfevex" --repeat 100 --mode "$mode" --iters 1
    done
  done
done

echo "loadavg_after: $(cat /proc/loadavg)"
echo "=== HOLD 1 END $(date -u +%FT%TZ) ==="
