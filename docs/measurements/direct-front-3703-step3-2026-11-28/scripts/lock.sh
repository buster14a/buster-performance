#!/bin/bash
# lock.sh NAME COMMAND...: one command on the 9700X under its lock (a run a hold), with a timeout; the busiest
# processes and the load before and after, inside the hold.
name=$1; shift
exec env EXCLUSIVE_OWNER=claude-ritchie-5xbsze EXCLUSIVE_TITLE="Two-pass front (step 3 of #3703): $name" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3703 \
  timeout -k 5 ${LOCK_TIMEOUT:-14400} ~/buster-fast-bench/exclusive.sh bash -c 'echo "load before: $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -5; "$@"; status=$?; echo "load after: $(cat /proc/loadavg)"; exit $status' lock "$@"
