#!/bin/bash
cd "$(dirname "$0")"
L=~/buster-fast-bench/3743-claude/lock.sh
$L "build harness variant 3" bash -c './mk.sh newd 2>&1 | tail -1' > mk3.log 2>&1
$L "count harness variant 3" ./ab.sh main newd mainfront > ab3.log 2>&1
echo done > go3.done
