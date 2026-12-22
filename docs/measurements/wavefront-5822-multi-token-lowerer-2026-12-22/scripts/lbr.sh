#!/usr/bin/env bash
# benchpress side: lbr.sh BIN "CORPORA" SAMPLES: branch records of cold runs of the shipped driver and of the stage driver, aggregated for perf2bolt -pa (out/lbr/BIN_CORPUS_{cc,wf}.agg).
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh; mkdir -p out/lbr; b="$1"
agg() { perf script -i "$T/lbr.data" --comm "$1" -F brstack 2>/dev/null | awk '{
    pf=""; for (i=1;i<=NF;i++) { n=split($i,a,"/"); if (n<3) continue; f=a[1]; t=a[2];
      if (length(f)<14 && length(t)<14) { B[f" "t]++; if (a[3]=="M") M[f" "t]++ }
      if (pf!="" && length(pf)<14 && length(t)<14) F[t" "pf]++;
      pf=f } }
  END { for (k in B) print "B", substr(k,3,index(k," ")-3), substr(k,index(k," ")+3), B[k], M[k]+0; for (k in F) print "F", substr(k,3,index(k," ")-3), substr(k,index(k," ")+3), F[k] }'; }
for c in $2; do
  args_for "$c" "$T/lbr_$c.o"; n=${#ARGS[@]}; in="${ARGS[$((n-3))]}"; fl=("${ARGS[@]:0:$((n-3))}")
  s=$(date +%s%N); (cd "$RUNDIR"; for i in 1 2 3 4; do taskset -c 2 "$D/bin-$b/buster-wf-cc" "${ARGS[@]}" >/dev/null 2>&1; done); ns=$(( ($(date +%s%N)-s)/4 ))
  runs=$(( 2500000000/ns+1 )); cyc=$(( ns*5/1 )); per=$(( runs*cyc/$3 | 1 ))
  (cd "$RUNDIR"; taskset -c 2 perf record -q -e cycles:u -j any,u -c "$per" -o "$T/lbr.data" -- bash -c 'n=$1; shift; for ((i=0;i<n;i++)); do "$@" >/dev/null 2>&1; done' _ "$runs" "$D/bin-$b/buster-wf-cc" "${ARGS[@]}") >/dev/null 2>&1
  agg buster-wf-cc > "out/lbr/${b}_${c}_cc.agg"
  if [ "$c" = lua ] || [ "$c" = musl ]; then echo "$b $c runs $runs period $per lines $(wc -l < "out/lbr/${b}_${c}_cc.agg")"; continue; fi
  taskset -c 2 perf record -q -e cycles:u -j any,u -c "$per" -o "$T/lbr.data" -- "$D/bin-$b/buster-wf" --perf-stages $((runs/4+1)) "$in" "$T/lbr_$c.o" "${fl[@]}" >/dev/null 2>&1
  agg buster-wf > "out/lbr/${b}_${c}_wf.agg"
  echo "$b $c runs $runs period $per lines $(wc -l < "out/lbr/${b}_${c}_cc.agg") $(wc -l < "out/lbr/${b}_${c}_wf.agg") branches $(awk '$1=="B"{s+=$4} END{print s}' "out/lbr/${b}_${c}_cc.agg")"
done; rm -f "$T"/lbr*
