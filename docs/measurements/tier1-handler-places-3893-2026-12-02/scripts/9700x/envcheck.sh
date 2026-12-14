#!/bin/bash
# envcheck.sh: sqlite3.c --tier1 --lanes 1 user instructions of compiler-toggle with no variable, BUSTER_UNMERGE_OFF, an
# unrelated variable, and of compiler-base and the toggle-off launcher; 3 runs each, pinned to CPU 2, one hold.
. $(dirname $0)/common.sh
cd $W || exit 1
A="--tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c $I/sqlite/sqlite3.c -o /tmp/claude3893-env.o"
one() { taskset -c 2 perf stat -x, -e instructions:u,cycles:u -o /tmp/claude3893-env.txt "$@" > /dev/null 2>&1; echo "$(awk -F, '/^[0-9]/ {printf "%s=%s ", $3, $1}' /tmp/claude3893-env.txt)"; }
for r in 1 2 3; do
  echo "toggle-plain $(one ./compiler-toggle $A)"
  echo "toggle-unmerge-off $(env BUSTER_UNMERGE_OFF=1 bash -c "true" ; one env BUSTER_UNMERGE_OFF=1 ./compiler-toggle $A)"
  echo "toggle-dummy $(one env BUSTER_DUMMY_3893=1 ./compiler-toggle $A)"
  echo "toggle-plain-env $(one env ./compiler-toggle $A)"
  echo "base $(one ./compiler-base $A)"
  echo "launcher $(one ./toggle-off $A)"
done
rm -f /tmp/claude3893-env.o /tmp/claude3893-env.txt
