#!/bin/bash
# run1.sh LABEL COMMAND...: one command on the 9700X under its lock, pinned to CPU 2, with the busiest processes and
# the load before and after, inside the hold.
label=$1; shift
exec env EXCLUSIVE_OWNER=claude-3703-emit EXCLUSIVE_TITLE="Direct path step 1, the emitter: $label" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3703 \
  timeout -k 5 600 ~/buster-fast-bench/exclusive.sh bash -c 'echo "load-before $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -4 | sed "s/^/ps-before /"; taskset -c 2 "$@"; s=$?; echo "load-after $(cat /proc/loadavg)"; exit $s' run1 "$@"
