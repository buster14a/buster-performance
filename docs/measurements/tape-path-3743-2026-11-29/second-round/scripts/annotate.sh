#!/bin/bash
# annotate.sh NAME SYMBOL...: the hottest instructions of each symbol in the fused harness (cycles:u), with source lines
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
name=$1; shift
perf record -q -e cycles:u -c 50021 -o /dev/shm/3743-int-ann.data ./run.sh $name --repeat 300 -o /dev/shm/3743-int-ann.o > /dev/null 2>&1
for symbol in "$@"; do
  echo "== $symbol"
  perf annotate -i /dev/shm/3743-int-ann.data --stdio -l -s "$symbol" 2>/dev/null | grep -E "^ +[0-9]+\.[0-9]+ " | sort -rn | head -${ANN_LINES:-70} | cut -c1-200
done
echo "== lines"
perf report -i /dev/shm/3743-int-ann.data --no-children --stdio -s srcline 2>/dev/null | grep -v "^#" | grep -v "^$" | head -70 | cut -c1-120
rm -f /dev/shm/3743-int-ann.data /dev/shm/3743-int-ann.o
