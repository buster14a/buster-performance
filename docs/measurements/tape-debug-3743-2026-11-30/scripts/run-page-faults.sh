#!/bin/bash
# run-page-faults.sh NAME: page-faults.sh under the 9700X's lock.
cd "$(dirname "$0")"
EXCLUSIVE_OWNER=claude-3743-debug EXCLUSIVE_TITLE="Tape path -g (#3743): sqlite3.c's page faults by line" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 \
  timeout -k 5 1800 ~/buster-fast-bench/exclusive.sh ./page-faults.sh "$1" > "page-faults-$1.log" 2>&1
touch "page-faults-$1.done"
