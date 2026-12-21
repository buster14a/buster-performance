#!/usr/bin/env bash
# queue.sh WORKLOAD...: every job of the workloads, one lock hold each.
set -uo pipefail
B=$HOME/buster-fast-bench/5702-claude
X=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=claude-5702 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5702
for w in "$@"; do
    python3 "$B/scripts/frontier.py" plan "$w" > "$B/logs/plan.$w"
    while read -r limit job; do
        name=$(printf '%s' "$job" | tr ' ' '.')
        echo "== $job $(date -u +%T)"
        # shellcheck disable=SC2086
        EXCLUSIVE_TITLE="Build-and-run frontier: $job (buster#5702)" "$X" timeout -k 5 "$limit" python3 "$B/scripts/frontier.py" $job > "$B/logs/$name.log" 2>&1 < /dev/null
        echo "== $job exit $? $(date -u +%T)"
    done < "$B/logs/plan.$w"
done
echo QUEUE_DONE
