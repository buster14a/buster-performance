#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-2942 EXCLUSIVE_TITLE='Musl executable-copy measurements (#2942)'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2942
export LC_ALL=C
lock=$HOME/buster-fast-bench/exclusive.sh
cap=$1
mode=$2
label=$3
shift 3
if [[ $mode == pilot ]]; then
    timeout -k 10 900 "$lock" timeout -k 5 30 bash -euc '
        cc -std=c17 -Wall -Wextra -Werror -O2 scripts/tools/waitall.c -o waitall
        cc -std=c17 -Wall -Wextra -Werror -O2 page-residency.c -o page-residency
    ' > "raw/$label-build-tools.txt" 2>&1
fi
status=0
timeout -k 10 900 "$lock" timeout -k 5 "$cap" taskset -c 4 bash ./measure.sh "$mode" "$label" "$@" \
    > "raw/$label-lock.txt" 2>&1 || status=$?
printf '%s\n' "$status" > "raw/$label-exit.status"
exit "$status"
