#!/bin/bash
# annot.sh NAME SYMBOL...: where a function's cycles and mispredicted branches are, by instruction (those of 0.3% or more)
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
name=$1; shift
perf record -q -e cycles:u -c 50021 -o /dev/shm/3743-an-$name.data ./run.sh $name --repeat 300 > /dev/null 2>&1
perf record -q -e branch-misses:u -c 1009 -o /dev/shm/3743-an-$name.br.data ./run.sh $name --repeat 100 > /dev/null 2>&1
for symbol in "$@"; do
  echo "== $symbol: cycles by instruction"
  perf annotate -i /dev/shm/3743-an-$name.data --stdio -l --symbol=$symbol 2>/dev/null | grep -E "^ +[0-9]+\.[0-9]+ " | awk '$1 + 0 >= 0.3' | cut -c1-150
  echo "== $symbol: mispredicted branches by instruction"
  perf annotate -i /dev/shm/3743-an-$name.br.data --stdio -l --symbol=$symbol 2>/dev/null | grep -E "^ +[0-9]+\.[0-9]+ " | awk '$1 + 0 >= 1.0' | cut -c1-150
done
echo "== mispredicted branches by function"
perf report -i /dev/shm/3743-an-$name.br.data --no-children --percent-limit 1.5 --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -20
rm -f /dev/shm/3743-an-$name.data /dev/shm/3743-an-$name.br.data
