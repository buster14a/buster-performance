#!/bin/bash
# Each load is a hold of its own, one after another.
for x in "sqlite 25" "shell 25" "lua 25" "musl 9"; do set -- $x; ./lk.sh timeout -k 3 118 ./pair.sh $1 $2 > gate-$1.log 2>&1; echo "$1 exit $?" >> progress.txt; done; echo done >> progress.txt
