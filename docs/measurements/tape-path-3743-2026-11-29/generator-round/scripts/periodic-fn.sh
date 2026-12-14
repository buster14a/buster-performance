#!/bin/bash
# periodic-fn.sh BUILD FILE...: a profile by function of the tape harness on each FILE (20 compiles in a process),
# as samples (one a 100,003 cycles) so that files can be subtracted from one another. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
build=$1; shift
for f in "$@"; do
  echo "== $(basename $f)"
  perf record -q -e cycles:u -c 100003 -o /dev/shm/3743-periodic.data taskset -c 2 bin/tape-$build $f --repeat 20 -o /dev/shm/3743-periodic.o > /dev/null 2>&1
  perf report -i /dev/shm/3743-periodic.data --no-children --stdio -n 2>/dev/null | grep -v '^#' | grep -v '^$' | awk '{ printf "%s %s\n", $2, $NF }' | head -45
done
rm -f /dev/shm/3743-periodic.data /dev/shm/3743-periodic.o
