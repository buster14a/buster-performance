#!/bin/bash
# par.sh OUT aa|ab N: times the 64 cells of the sweep here, N at once, each on a core of its own (its sibling idle).
set -u
cd "$(dirname "$0")" || exit 2
here=$PWD; out=$1; mode=$2; n=$3; mkdir -p "$out/raw" "$out/claim"
export BUSTER_CAMPAIGN_DIRECTORY=$here BENCH_WAVEFRONT_MODE=balanced BENCH_WAVEFRONT_COPIES=2 BENCH_WAVEFRONT_REPS=25 BENCH_WAVEFRONT_FLAGS=
id=$(sha256sum < manifest | cut -c1-16)
start=${EPOCHREALTIME/./}
worker() {
    local cpu=$1 corpus pad name part t0 head
    for corpus in lnk raddbg musl1336 radbin sqlite3 shell lua33 ctest220; do for pad in 0 528 1056 1584 2112 2640 3168 3696; do
        name=p$pad-$corpus; mkdir "$out/claim/$name" 2>/dev/null || continue
        (( ${EPOCHREALTIME/./} - start > 95000000 )) && return
        part=$here/$out/raw/$name.part; mkdir -p "$part"; t0=${EPOCHREALTIME/./}
        head=head; [ "$mode" = aa ] && head=base
        BENCH_BASE_BINARY=$here/base/p$pad/x BENCH_HEAD_BINARY=$here/$head/p$pad/x BENCH_WAVEFRONT_ONLY=$corpus BENCH_WAVEFRONT_RAW=$part \
            taskset -c "$cpu" ./wf_bench --sweep time "complete sweep=$id cell=$name copies=2" > "$out/raw/$name.txt" 2>&1
        echo "$name cpu$cpu rc=$? $(( (${EPOCHREALTIME/./} - t0) / 1000 )) ms" >> "$out/log"
        mv "$part/$corpus.raw" "$out/raw/$name.raw" 2>/dev/null; rmdir "$part" 2>/dev/null
    done; done
}
cpus=(2 3 4 5 6 7)
for ((i = 0; i < n; i++)); do worker "${cpus[i]}" & done; wait
echo "total $(( (${EPOCHREALTIME/./} - start) / 1000 )) ms, $(ls "$out"/raw/*.raw 2>/dev/null | wc -l) cells" | tee -a "$out/log"
