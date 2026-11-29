#!/bin/bash
# lock.sh NAME COMMAND...: one command on the 9700X under its lock (a run a hold), with a timeout.
name=$1; shift
exec env EXCLUSIVE_OWNER=claude-gracious-carson-dcxcjd EXCLUSIVE_TITLE="Direct path PRs merge readiness (#3730): $name" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3730 \
  timeout -k 5 ${LOCK_TIMEOUT:-21600} ~/buster-fast-bench/exclusive.sh bash -c "echo \"load before: \$(cat /proc/loadavg)\"; \"\$@\"; status=\$?; echo \"load after: \$(cat /proc/loadavg)\"; exit \$status" lock "$@"
