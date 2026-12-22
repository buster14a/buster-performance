#!/bin/bash
# sweep.sh PAD...: each pad in holds of one group of corpora, base and head interleaved.
D="$HOME/buster-fast-bench/6008-claude"; cd "$D"
export EXCLUSIVE_OWNER=6008-claude EXCLUSIVE_TITLE="buster#6008 function qualifiers sweep" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6008
for p in "$@"; do for g in "sqlite shell radbin lnk" "lua musl raddbg"; do
  ~/buster-fast-bench/exclusive.sh timeout 170 bash -c "ps -eo psr,pcpu,etimes,comm --sort=-pcpu | sed -n 2,4p; cat /proc/loadavg; taskset -c 2 bash scripts/pair.sh $p 4 9 $g" || echo "FAILED $p $g"
done; done; echo sweep done
