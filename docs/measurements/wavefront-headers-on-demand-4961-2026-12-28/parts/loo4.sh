#!/usr/bin/env bash
# loo3.sh OUT ROUNDS REPS COPIES CORPORA ARM...: on the 9700X, under its lock: fresh file copies of each arm's placements ($PADS), then the harness
cd /dev/shm/claude-4961-loo || exit 1; O=$1; R=$2; Q=$3; K=$4; C=$5; shift 5; W=$PWD/copies.$O; mkdir "$W" "$W/out" || exit 1; A=()
for a in "$@"; do L=; for ((k = 0; k < K; k++)); do for p in ${PADS:-0 1056 2112}; do cp bin/$a.$p $W/$a.$p.$k; L+=,$W/$a.$p.$k; done; done; A+=("$a=${L#,}"); done
cd "$W/out" && LOO_SECONDS=${LOO_SECONDS:-90} ../../loo4 ../../args $R $Q 2 "$C" "${A[@]}" > ../../$O 2> ../../$O.err
