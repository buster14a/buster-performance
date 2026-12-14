#!/bin/bash
# run-profile.sh NAME: profile.sh under the 9700X's lock, its output in profile-NAME.txt.
cd "$(dirname "$0")"
EXCLUSIVE_OWNER=claude-3743-debug EXCLUSIVE_TITLE="Tape path -g (#3743): sqlite3.c's -g profile" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 \
  timeout -k 5 1800 ~/buster-fast-bench/exclusive.sh ./profile.sh > "profile-$1.txt" 2>&1
touch "profile-$1.done"
