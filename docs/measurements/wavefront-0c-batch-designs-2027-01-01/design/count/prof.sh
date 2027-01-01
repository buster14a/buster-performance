#!/bin/bash
# prof.sh CORPUS EVENT PERIOD OUT: samples only the chain with the handover
cd $(dirname $0); d=$(mktemp -d); mkfifo $d/c $d/a
ENGINE=$PWD PCTL=$d/c PACK=$d/a perf record -q -D -1 --control fifo:$d/c,$d/a -e $2 -c $3 -o $4 taskset -c ${CPU:-3} ./pipe4 $1 6144 first > /dev/null 2> $4.err; rm -rf $d
