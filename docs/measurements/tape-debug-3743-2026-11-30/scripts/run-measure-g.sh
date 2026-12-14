#!/bin/bash
# run-measure-g.sh ROUNDS NAME: measure-g.sh under the 9700X's lock, its output in results-NAME.txt.
cd "$(dirname "$0")"
EXCLUSIVE_OWNER=claude-3743-debug EXCLUSIVE_TITLE="Tape path -g (#3743): sqlite3.c, -g by main and by the branch" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 \
  timeout -k 5 3600 ~/buster-fast-bench/exclusive.sh ./measure-g.sh "$1" > "results-$2.txt" 2>&1
touch "measure-$2.done"
