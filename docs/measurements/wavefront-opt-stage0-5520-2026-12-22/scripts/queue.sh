#!/bin/bash
# queue.sh: one hold of the lock per line of the plan, never one around the series
cd "$(dirname "$0")" || exit 1; export EXCLUSIVE_OWNER=claude-5520-stage0 EXCLUSIVE_TITLE="Optimizer baselines (stage 0 of #5520's plan)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5520
while read -r line; do [ -e STOP ] && break; t=$(date +%s); ~/buster-fast-bench/exclusive.sh timeout 118 bash ./hold.sh $line < /dev/null >> queue.err 2>&1; s=$?; echo "$line exit $s after $(( $(date +%s) - t )) s with the wait, $(date -u +%T)" >> queue.log; sleep 3; done < "$1"; echo "queue $1 done" >> queue.log
