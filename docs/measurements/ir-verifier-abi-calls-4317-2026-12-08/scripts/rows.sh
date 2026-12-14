#!/bin/bash
# rows.sh OUT ROUNDS VARIANT...: benchmark-ir --only verify --rows KIND --every N at seven sizes by compiler-VARIANT,
# the variants' order turning each round. Run under the lock, on CPU 2. One line a run:
# VARIANT ROUND KIND EVERY INSTRUCTIONS NS_PER_INSTRUCTION (the run's last function; its 32-instruction one is a row too).
set -uo pipefail
cd ~/buster-fast-bench/3449-claude-epic || exit 1
D=$PWD
out=$D/$1; rounds=$2; shift 2
variants=("$@")
mkdir -p "$out"
export LC_ALL=C
n=${#variants[@]}
date -u +%FT%TZ > "$out/start"
: > "$out/rows.txt"
for ((r = 0; r < rounds; r++)); do
    for ((k = 0; k < n; k++)); do
        v=${variants[$(((k + r) % n))]}
        for kind in ${KINDS:-hint indirect atomic stack fence abi}; do
            case $kind in hint|indirect) periods="16 4" ;; *) periods="16 4 1" ;; esac
            for every in $periods; do
                for size in ${SIZES:-32 128 512 2048 8192 32768 262144}; do
                    taskset -c 2 "$D/compiler-$v" benchmark-ir --only verify --passes 7 --instructions $size --rows $kind --every $every 2>> "$out/stderr.txt" |
                        awk -v v=$v -v r=$r -v kind=$kind -v every=$every '/^function:/ { size = $2 } /^verify/ { ns = $3 } END { print v, r, kind, every, size, ns }' >> "$out/rows.txt"
                done
            done
        done
    done
done
date -u +%FT%TZ > "$out/end"
echo done > "$out/done"
