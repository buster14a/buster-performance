#!/bin/bash
# run-progs.sh OUTDIR [st|lua|both]: callgrind each workload; totals.txt holds "workload instructions".
set -euo pipefail
out=$1; which=${2:-both}
in=/root/inputs
run_one() {
  local app=$1 work=$2
  local dir="$out/cap-$work"; mkdir -p "$dir"; cd "$dir"
  if [[ $app == speedtest1 ]]; then
    rm -rf db; mkdir db
    params=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
    "$out/speedtest1" "${params[@]}" --verify db/verify.db > verify.out 2>&1 || true
    grep -F 'Verification Hash' verify.out > hash.txt || true
    rm -rf db; mkdir db
    valgrind --tool=callgrind --callgrind-out-file=timing.cg "$out/speedtest1" "${params[@]}" db/counts.db > output 2> diagnostic.log
  else
    valgrind --tool=callgrind --callgrind-out-file=timing.cg "$out/lua" "$in/scripts/$work.lua" > output 2> diagnostic.log
  fi
  callgrind_annotate --threshold=100 timing.cg 2>/dev/null | sed -n '/Ir *file:function/,$p' | tail -n +3 | awk 'NF>=2{gsub(",","",$1); n=split($(NF-1),a,":"); print $1, a[n]}' > functions.txt
  grep -m1 'Collected' diagnostic.log | awk '{print $NF}' > total.txt
}
if [[ $which == st || $which == both ]]; then run_one speedtest1 speedtest1 & fi
if [[ $which == lua || $which == both ]]; then
  for w in tables arithmetic calls strings closures; do run_one lua $w & done
fi
wait
