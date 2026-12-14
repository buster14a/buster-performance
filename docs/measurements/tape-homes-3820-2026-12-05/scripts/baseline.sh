#!/bin/bash
# The baseline (2026-12-05): c84011a1's -c (the direct path, then the full pipeline; Lua's lvm.c went to the full
# pipeline) against main 4ac7e36c's -c (the tape path), and main with lvm.c alone by the full pipeline (--no-tape),
# which says how much of Lua's gap is lvm.c's code.
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
printf 'direct\tdirect\t-\ntape\tmain\t-\ntapelvm0\tmain\tlvm\n' > $W/configs.tsv
./tree.sh direct c84011a1f0fa8f7aceec75da863311f04f2b5401 || exit 1
./tree.sh main 4ac7e36c01fe3b3a02ea77ece437644f899e83c1 || exit 1
echo trees-done $(date -Is)
./objects.sh direct tape tapelvm0
echo objects-done $(date -Is)
for p in calls arithmetic musl closures strings tables speedtest1; do ./run.sh $p 11 direct tape tapelvm0; done
./summarize.sh direct,tape,tapelvm0 calls arithmetic musl closures strings tables speedtest1 > $W/results/baseline.tsv
echo baseline-done $(date -Is)
