#!/bin/bash
# go.sh: the variants built (a hold), then counted (a hold).
cd "$(dirname "$0")"
L=~/buster-fast-bench/3743-claude/lock.sh
$L "build harness variants" bash -c 'for n in main new mainfront; do ./mk.sh $n 2>&1 | tail -1; done' > mk.log 2>&1
$L "count harness variants" ./ab.sh main new mainfront > ab.log 2>&1
echo done > go.done
