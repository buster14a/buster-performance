#!/bin/bash
# queue.sh PLAN: one hold of the lock for each line of the plan, never one around them all
cd "$(dirname "$0")" || exit 1; export EXCLUSIVE_OWNER=claude-6103-homes EXCLUSIVE_TITLE="Homes IR: compile times" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6103
while read -r line; do [ -e STOP ] && break; t=$(date +%s); ~/buster-fast-bench/exclusive.sh timeout 118 bash $line < /dev/null >> queue.err 2>&1; s=$?; echo "$line exit $s after $(( $(date +%s) - t )) s with the wait, $(date -u +%T)" >> queue.log; sleep 2; done < "$1"; echo "queue $1 done" >> queue.log
