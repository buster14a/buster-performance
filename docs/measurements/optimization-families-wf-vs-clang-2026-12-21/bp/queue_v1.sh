#!/bin/bash
# queue_v1.sh PLAN: one hold of the lock per line of PLAN ("MODE ROUND CFG..."), never one around the series.
set -u
D=$HOME/buster-fast-bench/optfam-claude
plan=$1
n=0
while read -r line
do
    n=$((n + 1))
    [ -e "$D/STOP" ] && { echo "stopped before line $n" >> "$D/out/queue.log"; break; }
    # shellcheck disable=SC2086
    EXCLUSIVE_OWNER=claude-optfam EXCLUSIVE_TITLE="Optimization families behind clang's lead over Wavefront" EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLnvSKdLyMUeJ6hW5uvC \
        "$HOME/buster-fast-bench/exclusive.sh" "$D/run_chunk_v1.sh" $line < /dev/null >> "$D/out/queue.log" 2>&1
    echo "line $n status $? $(date -u +%FT%TZ)" >> "$D/out/queue.log"
    sleep 3
done < "$plan"
echo "queue done $(date -u +%FT%TZ)" >> "$D/out/queue.log"
