#!/usr/bin/env bash
# Rung S0 of the design's self-hosting ladder, as a probe: wavefront compiles the repository's plain-C tools; two of
# them are linked (clang, GNU ld) and run over every tracked path against clang-built references. Usage: selfhost.sh BUSTER_CHECKOUT WF SCRATCH
set -uo pipefail
repo=$1 wf=$2 scratch=$3
mkdir -p "$scratch"
cd "$repo"
for f in tools/ci/style.c tools/ci/single_return.c tools/dco/dco.c tools/wavefront/wf_gates.c tools/wavefront/wf_bench.c \
    tools/ci/changes.c tools/ci/costs.c tools/ci/timings.c tools/ci/campaign.c tools/ci/bench.c tools/ci/cached-download.c \
    tools/wavefront/wf_cc.c tools/wavefront/wf_driver.c; do
    b=$(basename "$f" .c)
    if timeout 60 "$wf" -Isrc -c "$f" -o "$scratch/$b.o" > "$scratch/$b.log" 2>&1; then
        printf 'compiled\t%s\t%s bytes\n' "$f" "$(stat -c %s "$scratch/$b.o")"
    else
        printf 'refused\t%s\t%s\n' "$f" "$(head -c 200 "$scratch/$b.log" | tr '\n' ' ')"
    fi
done
for b in style single_return; do
    clang -no-pie "$scratch/$b.o" -o "$scratch/$b.wf" -lm
    clang -O1 "tools/ci/$b.c" -o "$scratch/$b.ref"
done
git ls-files -z > "$scratch/files.z"
for run in "style self-test" "style list" "style show" "style check tools/ci/style-allowed.txt" "single_return list" "single_return check"; do
    set -- $run
    "$scratch/$1.wf" "$2" ${3:-} < "$scratch/files.z" > "$scratch/wf.out" 2>&1; a=$?
    "$scratch/$1.ref" "$2" ${3:-} < "$scratch/files.z" > "$scratch/ref.out" 2>&1; c=$?
    printf 'run\t%s\twavefront-built exit %d, clang-built exit %d, output %s (%d bytes)\n' "$run" "$a" "$c" \
        "$(cmp -s "$scratch/wf.out" "$scratch/ref.out" && echo identical || echo DIFFERENT)" "$(wc -c < "$scratch/ref.out")"
done
