#!/bin/bash
# Runs one script under the 9700X's lock, detached, with its log and an exit line: hold.sh NAME SCRIPT [ARGS...]
D=$HOME/buster-fast-bench/inflate-census-claude/steps
name=$1; shift
mkdir -p $D/results
EXCLUSIVE_OWNER=claude-inflate-steps \
EXCLUSIVE_TITLE="Inflate step table (buster#5705): decoder and -gz links, base against head" \
EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5705 \
    $HOME/buster-fast-bench/exclusive.sh timeout -k 10 "${HOLD_SECONDS:-540}" "$@" > $D/results/$name.log 2>&1
echo "hold exit $?" >> $D/results/$name.log
