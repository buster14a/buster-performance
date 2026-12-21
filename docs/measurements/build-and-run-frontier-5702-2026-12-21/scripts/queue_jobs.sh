#!/usr/bin/env bash
# queue_jobs.sh FILE: the jobs of FILE ("LIMIT JOB..." a line), one lock hold each.
set -uo pipefail
B=$HOME/buster-fast-bench/5702-claude
X=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=claude-5702 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5702
while read -r limit job; do
    name=$(printf '%s' "$job" | tr ' ' '.')
    echo "== $job $(date -u +%T)"
    # shellcheck disable=SC2086
    EXCLUSIVE_TITLE="Build-and-run frontier: $job (buster#5702)" "$X" timeout -k 5 "$limit" python3 "$B/scripts/frontier.py" $job > "$B/logs/$name.log" 2>&1 < /dev/null
    echo "== $job exit $? $(date -u +%T)"
done < "$1"
echo QUEUE_DONE
