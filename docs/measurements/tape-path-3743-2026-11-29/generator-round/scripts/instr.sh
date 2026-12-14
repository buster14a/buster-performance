#!/bin/bash
# instr.sh NAME SYMBOL...: where each symbol's instructions are, by source line (instructions:u, a sample every
# 100,003, 300 compiles in a process: below the host's sample-rate limit), and each symbol's share. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
name=$1; shift
perf record -q -e instructions:u -c 100003 -o /dev/shm/3743-int-ins.data ./run.sh $name --repeat 300 -o /dev/shm/3743-int-ins.o > /dev/null 2>&1
echo "== by function (instructions)"
perf report -i /dev/shm/3743-int-ins.data --no-children --percent-limit 0.7 --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -40
for symbol in "$@"; do
  echo "== $symbol"
  perf annotate -i /dev/shm/3743-int-ins.data --stdio -l -s "$symbol" 2>/dev/null | grep -E "^ +[0-9]+\.[0-9]+ +c_tape" | sort -rn | head -${ANN_LINES:-60} | cut -c1-80
done
rm -f /dev/shm/3743-int-ins.data /dev/shm/3743-int-ins.o
