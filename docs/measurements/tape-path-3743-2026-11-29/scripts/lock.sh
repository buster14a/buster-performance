#!/bin/bash
# lock.sh NAME COMMAND...: one command on the 9700X under its lock (a run a hold), with a timeout; the busiest
# processes and the load before and after, inside the hold.
name=$1; shift
exec env EXCLUSIVE_OWNER=claude-3743-jybvh7 EXCLUSIVE_TITLE="One-core several-GB/s direct path (#3743): $name" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 \
  timeout -k 5 ${LOCK_TIMEOUT:-3600} ~/buster-fast-bench/exclusive.sh bash -c 'echo "load before: $(cat /proc/loadavg)" >&2; "$@"; status=$?; echo "load after: $(cat /proc/loadavg)" >&2; exit $status' lock "$@"
