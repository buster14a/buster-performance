#!/bin/bash
# Runs one script under the 9700X's lock, detached, with its log and an exit line: hold.sh NAME SCRIPT [ARGS...]
D=$HOME/buster-fast-bench/inflate-census-claude
name=$1; shift
mkdir -p $D/results
EXCLUSIVE_OWNER=claude-inflate-census \
EXCLUSIVE_TITLE="Inflate census: inflate.c on compressed debug sections (ideas from Rattle)" \
EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLnvJnhnCz43WF2XXvF8 \
    $HOME/buster-fast-bench/exclusive.sh timeout -k 10 "${HOLD_SECONDS:-540}" "$@" > $D/results/$name.log 2>&1
echo "hold exit $?" >> $D/results/$name.log
