#!/usr/bin/env bash
B=$HOME/buster-fast-bench/5702-claude
clang -O2 -Wall -Wextra -Werror $B/scripts/runlist.c -o $B/bin/runlist || exit 1
cd /dev/shm/5702-claude/smoke && ./st --memdb --verify --size 5 | grep -v -E '^ *[0-9]+ - ' | cut -c1-200
