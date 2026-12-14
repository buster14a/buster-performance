#!/bin/bash
# lua-time.sh OUT ROUNDS VARIANT...: lua-link.sh by compiler-VARIANT with --time --lanes 1 on CPU 2, 10 links a variant
# a round, the variants' order turning; each round under the host's lock, with the busiest processes and the load.
set -uo pipefail
cd ~/buster-fast-bench/4356-claude || exit 1
D=$PWD
export EXCLUSIVE_OWNER=claude-4356 EXCLUSIVE_TITLE='GitHub issue #4356: debug relocation batches' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4356
out=$D/$1; rounds=$2; shift 2
variants=("$@"); n=${#variants[@]}
mkdir "$out" || exit 1
for ((r = 0; r < rounds; r++)); do
    order=""
    for ((k = 0; k < n; k++)); do order="$order ${variants[$(((k + r) % n))]}"; done
    ~/buster-fast-bench/exclusive.sh bash -c "{ cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > '$out/round-$r.ps'; for v in $order; do for t in 0 1 2 3 4 5 6 7 8 9; do timeout -k 5 60 taskset -c 2 '$D/lua-link.sh' '$D/compiler-'\$v '$out/lua-'\$v --time --lanes 1 2>> '$out/'\$v.txt; done; done"
done
echo done > "$out/done"
