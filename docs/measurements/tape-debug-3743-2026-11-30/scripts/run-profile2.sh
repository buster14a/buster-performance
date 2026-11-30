#!/bin/bash
# run-profile2.sh NAME: profile2.sh under the 9700X's lock.
cd "$(dirname "$0")"
EXCLUSIVE_OWNER=claude-3743-debug EXCLUSIVE_TITLE="Tape path -g (#3743): sqlite3.c's -g profile" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 \
  timeout -k 5 1800 ~/buster-fast-bench/exclusive.sh ./profile2.sh "$1" > "profile2-$1.log" 2>&1
touch "profile2-$1.done"
