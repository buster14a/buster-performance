#!/bin/bash
# turn.sh TAG LINK ARMS LAYOUTS ROUNDS WORKLOADS...
D=~/buster-fast-bench/6534-claude; cd $D; tag=$1 link=$2; shift 2
[ -e data/$tag.tsv ] && exit 3
EXCLUSIVE_OWNER=claude-6534 EXCLUSIVE_TITLE="Wavefront: computed gotos that read the table in the jump (#6534)" EXCLUSIVE_LINK=$link ~/buster-fast-bench/exclusive.sh timeout -k 5 170 taskset -c 2 bash -c '
date -u +%FT%TZ; cat /proc/loadavg; ps -eo psr,pcpu,etimes --sort=-pcpu | head -8
bash kit/whole "$@"; s=$?
date -u +%FT%TZ; cat /proc/loadavg; ps -eo psr,pcpu,etimes --sort=-pcpu | head -8
[ $s = 0 ] && echo COMPLETE' _ $tag "$@" > logs/$tag 2>&1
