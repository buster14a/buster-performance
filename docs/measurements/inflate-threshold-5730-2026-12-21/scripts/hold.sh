#!/bin/bash
# Runs one script under the 9700X's lock, detached, with its log and an exit line: hold.sh NAME SCRIPT [ARGS...]
D=$HOME/buster-fast-bench/5730-opencode
name=$1; shift
mkdir -p $D/results
EXCLUSIVE_OWNER=opencode-5730 \
EXCLUSIVE_TITLE="Inflate short-stream step-table threshold (buster#5730)" \
EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5730 \
    $HOME/buster-fast-bench/exclusive.sh timeout -k 10 "${HOLD_SECONDS:-540}" "$@" > $D/results/$name.log 2>&1
echo "hold exit $?" >> $D/results/$name.log
