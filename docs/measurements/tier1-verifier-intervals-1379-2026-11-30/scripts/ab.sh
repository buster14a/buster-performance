#!/bin/bash
# Issue 1379 (session p8stzc): once both trees' placements are built, time them on sqlite3.c and lvm.c, write the
# head's objects and profile it. Usage: ab.sh BASE HEAD LABEL (each step takes the lock itself)
set -uo pipefail
cd "$(dirname "$0")"
base=$1; head=$2; label=$3
until test -f shifts-$base.done -a -f shifts-$head.done; do sleep 5; done
./placements.sh $label sqlite 10 $base $head
./placements.sh $label lua 10 $base $head
./objects.sh $PWD/shifts-$head/compiler-0 $head
./profile.sh $PWD/shifts-$head/compiler-0 $head
touch out/$label.done
