#!/usr/bin/env bash
# chain.sh: setup, compilers, objects, timing, compile time and the analysis in turn; chain.log says how far it got.
. $(dirname $0)/common.sh
cd $W || exit 1
step() { log "$1 start"; ./$1 && log "$1 done" || { log "$1 FAILED"; exit 1; }; }
step compilers-head.sh
step objects.sh
step time.sh
cc -O2 -o analyze analyze.c -lm
./analyze < runs/runs.txt > analysis.txt 2>&1
log "analysis done"
step compile.sh
log "chain done"
