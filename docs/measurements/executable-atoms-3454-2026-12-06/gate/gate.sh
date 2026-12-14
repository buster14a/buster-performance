#!/bin/bash
# gate.sh OUT ROUNDS LANES CPUS VARIANT...: benchmark-executable's links by compiler-VARIANT (dynamic PIEs, static
# executables, static PIEs and shared libraries of 1, 64, 2,000 and 180,000 workers) on LANES lanes, pinned to CPUS,
# the variants' order turning each round; MODES names the kinds of link when not all four. Each run takes the host's
# lock by itself.
set -uo pipefail
cd ~/buster-fast-bench/3454-atoms-claude-fable || exit 1
D=$PWD
export EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE='executable atom blocks' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
L=$HOME/buster-fast-bench/exclusive.sh
out=$D/$1; rounds=$2; lanes=$3; cpus=$4; shift 4
variants=("$@")
mkdir -p "$out"
work=/dev/shm/claude-fable-3454-atoms
n=${#variants[@]}
date -u +%FT%TZ > "$out/start"
for ((r = 0; r < rounds; r++)); do
    for mode in ${MODES:-dynamic static static-pie shared}; do
        for ((k = 0; k < n; k++)); do
            v=${variants[$(((k + r) % n))]}
            rm -rf "$work"; mkdir -p "$work"
            $L taskset -c "$cpus" "$D/compiler-$v" benchmark-executable --only $mode --lanes "$lanes" --directory "$work" > "$out/$mode-$v-$r.txt" 2>&1; echo "$v $mode $r: $?" >> "$out/status.txt"
        done
    done
done
rm -rf "$work"
date -u +%FT%TZ > "$out/end"
echo done > "$out/done"
