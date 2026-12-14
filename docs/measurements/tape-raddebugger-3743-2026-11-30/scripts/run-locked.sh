#!/bin/bash
# run-locked.sh: measure.sh as one hold of the 9700X's lock, its output in results.txt, then a .done file.
cd "$(dirname "$0")"
EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="Tape compile raddebugger (#3743): sqlite3.c base vs head" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 \
  timeout -k 5 7200 ~/buster-fast-bench/exclusive.sh ./measure.sh > results.txt 2>&1
touch measure.done
