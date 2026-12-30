#!/bin/bash
# cnt9.sh BUILD ROW...: counts rows into out/BUILD.ROW
. /root/w.env; n=$1; shift
run() { n=$1; c=$2; o=$W/out/$n.$c; case $c in lua33:1) m=each:12; k=lua33;; musl1336:1) m=each:24; k=musl1336;; ctest220:1) m=each:44; k=ctest220;; *) m=batch; k=$c;; esac; timeout 300 python3 $W/tools/spmu.py run $W/bin/$n/buster-cc $k $o $m > /dev/null; }
export -f run; export W WF_SCRATCH; for c in $*; do echo $n $c; done | xargs -P 4 -L 1 bash -c 'run $0 $1'
