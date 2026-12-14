#!/usr/bin/env bash
# run.sh NAME TIMEOUT CMD...: CMD under the lock, detached by the caller; NAME.out, NAME.done.
. $(dirname $0)/common.sh
cd $W
n=$1 t=$2; shift 2
rm -f $n.done
$L timeout -k 5 $t "$@" > $n.out 2>&1
echo "exit $?" >> $n.out
touch $n.done
