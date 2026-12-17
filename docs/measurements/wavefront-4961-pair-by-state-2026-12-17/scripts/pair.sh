#!/usr/bin/env bash
# pair.sh WFB OUTFILE REPS CORPUS LABEL_A BIN_A LABEL_B BIN_B [extra wf_bench flags...]: one paired cell, as #5212's ab_7.sh
# ran it (outputs on /dev/shm; batches share one -C directory), under the lock and a timeout. Raw samples to OUTFILE.raw.
set -euo pipefail
DIR=~/buster-fast-bench/5266-claude
WFB="$1"; OUTF="$2"; REPS="$3"; CORPUS="$4"; LA="$5"; BA="$6"; LB="$7"; BB="$8"
shift 8
source "$DIR/args.sh"
mkdir -p "$TMP/lua" "$TMP/musl"
args_for "$CORPUS" a; ARGS_A=("${ARGS[@]}")
args_for "$CORPUS" b; ARGS_B=("${ARGS[@]}")
set +e
"$DIR/lock.sh" timeout -k 5 300 "$WFB" --cpu 2 --reps "$REPS" "$@" "${WFB_C[@]}" --raw "$OUTF.raw" --pair -- \
  "$LA" "$BA" "${ARGS_A[@]}" ::: "$LB" "$BB" "${ARGS_B[@]}" > "$OUTF" 2> "$OUTF.err"
rc=$?
set -e
echo "exit $rc" >> "$OUTF"
cat "$OUTF"
