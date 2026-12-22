#!/bin/bash
# retest2.sh: sqlite3.c at pad 0 and Lua at pad 1056 with three times the rounds and eight copies an arm, twice each
cd ~/buster-fast-bench/5836-claude
for k in 1 2; do for t in "sqlite 0" "lua 1056"; do set -- $t; EXCLUSIVE_OWNER=claude-5836 EXCLUSIVE_TITLE="Wavefront: refuse skipped tokens (#5836)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6034 LOADS=$1 RAW=-re$k ~/buster-fast-bench/exclusive.sh timeout 118 ./pairx.sh 61 8 $2; echo "retest $k $t exit $?"; done; done > re2.out 2> re2.err; echo done >> re2.out
