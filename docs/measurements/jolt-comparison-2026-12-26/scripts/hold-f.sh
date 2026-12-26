#!/bin/bash
# buster's stages on SQLite as written and preprocessed: what the front end costs on C without macros and comments.
. "$(dirname "$0")/common.sh"
state start > raw/f.host; cp e/in/* $T/; D="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION"
for r in 1 2 3; do for u in sqlite3 sqlite3pp lvmpp; do
  taskset -c 2 bin/buster-wf --perf-stages 7 $T/$u.c $T/ws.o $D > raw/f.$u.$r.txt 2>&1
done; done
for r in $(seq 1 15); do for u in sqlite3 sqlite3pp lvmpp; do one wf0.$u $E1 bin/buster-wf-cc $D -c $T/$u.c -o $T/$u.o; done; done > raw/f.tsv
state end >> raw/f.host
