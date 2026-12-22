#!/bin/bash
# One hold: stages.sh INPUT ROUNDS. --time's `open` stage and the resolution's `headers` phase (us) of default links of
# the uncompressed input by main and the head in turn: where the weighing runs, and where its header pages were read.
set -u
D=$HOME/buster-fast-bench/5847-claude
O=/dev/shm/5847-claude-stages
cd $D || exit 1
mkdir -p $O
for r in $(seq 1 $2); do
    order="main head"; [ $((r % 2)) = 0 ] && order="head main"
    for b in $order; do
        mapfile -t args < results/link-$1.args
        args=("${args[@]//VARIANT/none}"); args=("${args[@]//OUTPUT/$O/$1-$b.out}")
        bin/compiler-$b link-foreign --time "${args[@]}" 2>&1 | awk -v b=$b '$1 == "open" { o = $2 } $1 == "resolve" { for (i = 1; i < NF; i++) if ($i == "headers") h = $(i + 1); t = $2 } END { print b, o * 1000, h * 1000, t * 1000 }'
    done
done > results/stages-$1.txt
rm -rf $O
for b in main head; do for c in 2 3 4; do
    grep "^$b" results/stages-$1.txt | cut -d' ' -f$c | sort -n | awk -v b=$b -v c=$c '{ v[NR] = $1 } END { split("x open headers resolve", n, " "); printf "%s %s median %.1f us (quartiles %.1f %.1f)\n", b, n[c], v[int((NR + 1) / 2)], v[int((NR + 3) / 4)], v[int((3 * NR + 1) / 4)] }'
done; done
