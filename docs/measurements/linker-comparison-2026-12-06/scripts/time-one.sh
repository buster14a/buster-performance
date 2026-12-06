#!/bin/bash
# One hold: times one list with linkbench (WARMUPS ROUNDS PAUSE_MS MAX_SECONDS), recording what else ran.
D=$HOME/buster-fast-bench/linkers-claude
cd $D
list=$1
input=${list%.*}
mkdir -p results/time /dev/shm/linkers-claude/$input
snapshot() { date -Is; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
snapshot > results/time/$list.env
bin/linkbench scripts/lists/$list.list "$2" "$3" "$4" "$5" > results/time/$list.tsv 2> results/time/$list.err
echo "linkbench exit $?" >> results/time/$list.err
snapshot >> results/time/$list.env
du -sh /dev/shm/linkers-claude/$input >> results/time/$list.env
ls -la /dev/shm/linkers-claude/$input >> results/time/$list.env
rm -rf /dev/shm/linkers-claude/$input
