#!/bin/bash
cd "$(dirname "$0")"
EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="Tape compile raddebugger (#3743): sqlite3.c, main against the branch" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 \
  timeout -k 5 7200 ~/buster-fast-bench/exclusive.sh ./measure-final.sh > results-final.txt 2>&1
touch measure-final.done
