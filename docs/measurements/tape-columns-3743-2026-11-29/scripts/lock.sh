#!/bin/bash
# lock.sh NAME COMMAND...: one command on the 9700X under its lock (a run a hold), with a timeout; the busiest
# processes and the load before and after, inside the hold.
name=$1; shift
exec env EXCLUSIVE_OWNER=claude-3743-columns EXCLUSIVE_TITLE="Compile by columns, one core (#3743): $name" EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLnsNeYJMKvPZPbxQ2zp \
  timeout -k 5 ${LOCK_TIMEOUT:-1800} ~/buster-fast-bench/exclusive.sh bash -c 'echo "load before: $(cat /proc/loadavg)" >&2; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6 >&2; "$@"; status=$?; echo "load after: $(cat /proc/loadavg)" >&2; exit $status' lock "$@"
