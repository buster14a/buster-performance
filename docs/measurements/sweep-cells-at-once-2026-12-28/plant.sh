#!/bin/bash
# plant.sh OUT HEAD FLAG "PADS" MODE: times raddbg, musl1336 and lnk, base against HEAD, at PADS. MODE both: one at a time on
# CPU 2 and then four at once on CPUs 2 to 5; four: four at once alone. BASE and HEAD are directories with p*/buster-cc.
set -u
cd "$(dirname "$0")" || exit 2
here=$PWD; out=$1; head=$2; flag=$3; pads=$4; mode=$5; base=${6:-base}; limit=${LIMIT:-100}; mkdir -p "$out"
export BUSTER_CAMPAIGN_DIRECTORY=$here BENCH_WAVEFRONT_MODE=balanced BENCH_WAVEFRONT_COPIES=2 BENCH_WAVEFRONT_REPS=25 BENCH_WAVEFRONT_FLAGS=$flag
start=${EPOCHREALTIME/./}
cells=(); for pad in $pads; do for corpus in raddbg musl1336 lnk; do cells+=("p$pad-$corpus"); done; done
cell() { # KIND CPU NAME
    local pad=${3%%-*} corpus=${3#*-} part=$here/$out/$1/$3.part t0=${EPOCHREALTIME/./}
    mkdir -p "$part"
    BENCH_BASE_BINARY=$here/$base/$pad/x BENCH_HEAD_BINARY=$here/$head/$pad/x BENCH_WAVEFRONT_ONLY=$corpus BENCH_WAVEFRONT_RAW=$part \
        taskset -c "$2" ./wf_bench --sweep time "test $out $1 $3" > "$here/$out/$1/$3.txt" 2>&1
    echo "$1 $3 cpu$2 rc=$? $(( (${EPOCHREALTIME/./} - t0) / 1000 )) ms" >> "$out/log"
    mv "$part/$corpus.raw" "$out/$1/$3.raw" 2>/dev/null; rmdir "$part" 2>/dev/null
}
worker() {
    local name
    for name in "${cells[@]}"; do
        mkdir "$out/claim-$name" 2>/dev/null || continue
        (( ${EPOCHREALTIME/./} - start > limit * 1000000 )) && { rmdir "$out/claim-$name"; return; }
        cell four "$1" "$name"
    done
}
if [ "$mode" = both ]; then for name in "${cells[@]}"; do cell alone 2 "$name"; done; fi
for cpu in 2 3 4 5; do worker $cpu & done; wait
echo "total $(( (${EPOCHREALTIME/./} - start) / 1000 )) ms, $(ls "$out"/four/*.raw | wc -l) four, $(ls "$out"/alone/*.raw 2>/dev/null | wc -l) alone" | tee -a "$out/log"
