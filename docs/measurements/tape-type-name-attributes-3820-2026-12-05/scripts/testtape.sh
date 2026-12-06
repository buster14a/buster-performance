#!/bin/bash
# testtape.sh TREE LOG: test-tape by TREE's compiler, under the lock, its output in results/LOG.
set -uo pipefail
. "$(dirname "$0")/common.sh"
cd $W/$1
$LOCK timeout -k 15 900 ./build/compiler test-tape > $W/results/$2 2>&1
echo "exit $?"
tail -5 $W/results/$2
