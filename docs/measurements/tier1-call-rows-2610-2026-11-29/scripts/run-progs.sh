#!/bin/bash
# run-progs.sh OUTDIR [st|lua|both]: callgrind each workload, then gap's tagged counts.
set -euo pipefail
out=$1; which=${2:-st}
in=/root/inputs
gap=/root/tools/gap
run_one() {
  local app=$1 work=$2
  local dir="$out/cap-$work"; mkdir -p "$dir"; cd "$dir"
  if [[ $app == speedtest1 ]]; then
    rm -rf db; mkdir db
    params=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
    "$out/speedtest1" "${params[@]}" --verify db/verify.db > verify.out 2>&1 || true
    grep -F 'Verification Hash' verify.out > hash.txt || true
    rm -rf db; mkdir db
    valgrind --tool=callgrind --dump-instr=yes --compress-pos=no --callgrind-out-file=timing.cg "$out/speedtest1" "${params[@]}" db/counts.db > output 2> diagnostic.log
  else
    valgrind --tool=callgrind --dump-instr=yes --compress-pos=no --callgrind-out-file=timing.cg "$out/lua" "$in/scripts/$work.lua" > output 2> diagnostic.log
  fi
  "$gap" count "$out/$app.dis" timing.cg "$out/$app" 0 "$out/$app.tags" > totals.tsv
  gzip -1f timing.cg
}
if [[ $which == st || $which == both ]]; then run_one speedtest1 speedtest1 & fi
if [[ $which == lua || $which == both ]]; then
  for w in tables arithmetic calls strings closures; do run_one lua $w & done
fi
wait
