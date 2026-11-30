#!/bin/bash
cd "$(dirname "$0")"
L=~/buster-fast-bench/3743-claude/lock.sh
$L "build harness variants 2" bash -c 'for n in newa newb newc; do ./mk.sh $n 2>&1 | tail -1; done' > mk2.log 2>&1
$L "count harness variants 2" ./ab.sh main newa newb newc > ab2.log 2>&1
echo done > go2.done
