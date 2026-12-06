#!/bin/bash
# probe-empty.sh: one empty unit's compile by the K binary (alone-env.patch's), plain -c, -c --tape and -c --tape-pipe,
# 200 runs each by perf stat on CPUs 3 and 4: where a piped one-window compile's extra instructions come from.
cd "$(dirname "$0")"
. ./common.sh
mkdir -p $T/probe && cd $T/probe
inner()
{
    for a in "-c" "-c --tape" "-c --tape-pipe"; do
        echo "== $a"
        taskset -c 3,4 perf stat -r 200 -x, -e instructions:u,cycles:u,cycles:k,page-faults $T/bin/kenv $a $W/empty.c -o e.o 2>&1 > /dev/null | cut -d, -f1,3
    done
}
export -f inner
export T W
$LOCK timeout -k 5 100 bash -c inner > $W/results/probe-empty.log 2>&1
echo probe-done >> $W/results/probe-empty.log
