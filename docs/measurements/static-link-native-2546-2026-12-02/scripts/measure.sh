#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
revision=${1:?compiler checkout}
export EXCLUSIVE_OWNER=2546-codex
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2546
for spec in prepare:1 fixed:1 clocks:1 warm:1 warm:2 clocks:2 fixed:2; do
    mode=${spec%:*}
    run=${spec#*:}
    EXCLUSIVE_TITLE="Static link #2546 $revision $mode $run" \
        "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 90 bash ./replay.sh "$revision" "$mode" "$run"
done
echo 'MEASURE_EXIT=0'
