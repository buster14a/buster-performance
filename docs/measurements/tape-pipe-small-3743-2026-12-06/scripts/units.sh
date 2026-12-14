#!/bin/bash
# units.sh NAME CORPUS [ONE PIPE]: each unit's median wall time over rounds 1 and up (runlist's per-command times) by
# each configuration of results/NAME/CORPUS, with its main file's bytes (units.CORPUS.tsv there); then what a size
# threshold on the main file would give, from those times: units under it compiled as ONE, the others as PIPE (tags,
# default main.one.3 and main.pipe.3+11), against each alone.
set -uo pipefail
. "$(dirname "$0")/common.sh"
name=$1 corpus=$2 one=${3:-main.one.3} pipe=${4:-main.pipe.3+11}
R=$W/results/$name/$corpus
tags=$(ls $R | sed -n 's/\.wall\.0$//p' | sort)
# (Working files on tmpfs: the 9700X's /home could not rename over a file on 2026-12-06, its btrfs metadata full.)
U=$T/units/$name.$corpus
mkdir -p $U
awk '{ for (i = 1; i <= NF; i += 1) if ($i == "-o") print $(i - 1) }' $W/lists/$corpus.main.one | while read -r f; do stat -c %s "$f"; done > $U/cols
header="unit	bytes"
for t in $tags; do
    # status lines: index, exit status, wall ns
    ls $R/$t.status.* | grep -v '\.status\.0$' | xargs cat | awk '{ print $1, $3 / 1e6 }' | sort -k1,1n -k2,2g | awk '
        { v[$1] = v[$1] " " $2; n[$1] += 1 }
        END { for (u in v) { split(substr(v[u], 2), a, " "); m = n[u] % 2 ? a[(n[u] + 1) / 2] : (a[n[u] / 2] + a[n[u] / 2 + 1]) / 2; print u, m } }' | sort -k1,1n | cut -d' ' -f2 > $U/median
    paste $U/cols $U/median > $U/next && mv $U/next $U/cols
    header="$header	$t"
done
{ echo "$header"; awk '{ printf "%d", NR - 1; for (i = 1; i <= NF; i += 1) printf "\t%s", $i; printf "\n" }' $U/cols; } > $R/units.$corpus.tsv
oc=$(head -1 $R/units.$corpus.tsv | tr '\t' '\n' | grep -nx "$one" | cut -d: -f1)
pc=$(head -1 $R/units.$corpus.tsv | tr '\t' '\n' | grep -nx "$pipe" | cut -d: -f1)
echo "$corpus: per-unit medians summed (ms), $one against $pipe, and a threshold on the main file's bytes"
tail -n +2 $R/units.$corpus.tsv | awk -v oc=$oc -v pc=$pc '
    { b[NR] = $2; o[NR] = $oc; p[NR] = $pc; so += $oc; sp += $pc }
    END {
        printf "  all one thread %.3f, all piped %.3f\n", so, sp
        split("1024 4096 16384 32768 65536 131072 262144 1048576", T, " ")
        for (k = 1; k <= 8; k += 1) { s = 0; piped = 0; for (i = 1; i <= NR; i += 1) { if (b[i] >= T[k]) { s += p[i]; piped += 1 } else s += o[i] } printf "  piped from %7d bytes: %.3f (%d units piped)\n", T[k], s, piped }
        best = 0; for (i = 1; i <= NR; i += 1) best += (o[i] < p[i] ? o[i] : p[i]); printf "  each unit its better: %.3f\n", best
    }'
