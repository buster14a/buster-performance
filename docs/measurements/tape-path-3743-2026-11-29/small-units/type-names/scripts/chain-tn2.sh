#!/bin/bash
# chain-tn2.sh: a sweep of eight placements of the tape harness on sqlite3.c: the pull request's head (int/src-h40)
# against the next piece (int/src-tn1); a hold a step.
cd ~/buster-fast-bench/3743-claude/int && ./sweep.sh tn1 h40 tn1 > sweep-tn1.out 2>&1
echo done > ../chain-tn2.done
