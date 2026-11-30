#!/bin/bash
# run-measure.sh ROUNDS NAME: measure.sh under the 9700X's lock, its output in results-NAME.txt.
cd "$(dirname "$0")"
EXCLUSIVE_OWNER=claude-3743-debug EXCLUSIVE_TITLE="Tape path -g (#3743): sqlite3.c, main against the branch, and -g" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 \
  timeout -k 5 3600 ~/buster-fast-bench/exclusive.sh ./measure.sh "$1" > "results-$2.txt" 2>&1
touch "measure-$2.done"
