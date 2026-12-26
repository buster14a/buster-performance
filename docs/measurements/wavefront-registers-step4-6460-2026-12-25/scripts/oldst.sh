#!/bin/bash
# oldst.sh OUT [NAME=VALUE...]: speedtest1 from the first prototype's driver, and its instructions by function
S=/tmp/claude-0/s/038137940478/scratchpad; o=$1; shift; mkdir -p $o; Q=$S/wf-inputs/corpus/sqlite; sq=(-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$Q")
export "$@" X=1; $S/step0/opt-count6 -O2 --opt-verify "${sq[@]}" -c $Q/sqlite3.c -o $o/sqlite3.o 2>/dev/null; $S/step0/opt-count6 -O2 --opt-verify "${sq[@]}" -c $S/step0/in/speedtest1.c -o $o/speedtest1.o 2>/dev/null; clang -no-pie $o/sqlite3.o $o/speedtest1.o -o $o/st -lm
cd $S/step0; ./cg.sh $o st 1 > $o/log 2>&1
