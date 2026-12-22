#!/usr/bin/env bash
# benchpress side: fsk.sh BIN RUNS "CORPORA": file-scope cost by declaration kind (the instrumented driver), summed over RUNS cold processes, in out/fsk/BIN_CORPUS.txt.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh; mkdir -p out/fsk
for c in $3; do args_for "$c" "$T/fsk_$c.o"; : > "out/fsk/$1_$c.txt"
  (cd "$RUNDIR"; for ((i=0;i<$2;i++)); do taskset -c 2 "$D/bin-$1/buster-wf-cc" "${ARGS[@]}" 2>&1 >/dev/null | grep "^FS[KP]" >> "$D/out/fsk/$1_$c.txt"; done)
  echo "$c $(grep -c "ALL" "out/fsk/$1_$c.txt") runs"
done; rm -f "$T"/fsk_*
