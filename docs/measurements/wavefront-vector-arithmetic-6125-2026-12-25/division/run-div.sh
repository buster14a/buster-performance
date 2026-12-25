#!/bin/sh
# Three repeats of divtime under one hold of a second.
cd "$HOME/buster-fast-bench/claude-6125-exec" || exit 1
EXCLUSIVE_OWNER=claude-6125 EXCLUSIVE_TITLE='S1 of SPMD C: what division of lanes costs (#6125)' EXCLUSIVE_LINK='https://github.com/buster14a/buster/issues/6125' \
    "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 30 taskset -c 2 sh -c './divtime; ./divtime; ./divtime' > div-out.txt 2> div-err.txt
echo "exit $?" >> div-out.txt
