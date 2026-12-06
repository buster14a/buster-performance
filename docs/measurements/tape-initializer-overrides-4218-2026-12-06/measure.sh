#!/bin/sh
cd "$HOME/buster-fast-bench/4218-claude" || exit 1
EXCLUSIVE_OWNER=claude-4218 EXCLUSIVE_TITLE="tape: linear initializer override checks (#4203, #4218): designator order timings" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4218 \
    ~/buster-fast-bench/exclusive.sh timeout -k 10 300 ./run.sh
echo "exit=$?"
