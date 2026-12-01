#!/usr/bin/env bash
# chain.sh: setup, links and checks, the timed rounds and the analysis in turn, started detached; chain.log says how far
# it got. compile.sh runs on its own.
. $(dirname $0)/common.sh
cd $W || exit 1
step() { echo "$(date -u +%FT%TZ) $1 start" >> chain.log; ./$1 && echo "$(date -u +%FT%TZ) $1 done" >> chain.log || { echo "$(date -u +%FT%TZ) $1 FAILED" >> chain.log; exit 1; }; }
export SHIFTS="$(seq -s " " 0 528 16368)" ROUNDS_ST=15
step setup.sh
step link.sh
step time.sh
cc -O2 -o analyze analyze.c -lm
./analyze < runs/runs.txt > analysis.txt 2>&1
echo "$(date -u +%FT%TZ) chain done" >> chain.log
