#!/bin/bash
# One script under the 9700X's lock, with its log and an exit line: hold.sh NAME COMMAND [ARGS...]
D=$HOME/buster-fast-bench/5847-claude
name=$1; shift
mkdir -p $D/results
EXCLUSIVE_OWNER=claude-5847 \
EXCLUSIVE_TITLE="buster-ld: lanes for compressed inputs (buster#5847)" \
EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5847 \
    $HOME/buster-fast-bench/exclusive.sh timeout -k 10 "${HOLD_SECONDS:-300}" "$@" > $D/results/$name.log 2>&1
echo "hold exit $?" >> $D/results/$name.log
