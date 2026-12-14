#!/bin/bash
# The head's own test commands that build and run these programs, a lock hold each:
# measure-tier1-programs --tape as the 9700X's programs step runs it (speedtest1 and Lua by Tier 0, --tier1, clang -O0
# and -O2, tcc and the tape path, 11 rounds on one CPU: the generated code's speed, the path's against Tier 0's, and
# how long the step takes with the path's build) and test-sqlite (SQLite's shell by clang -O0, Tier 0, --tier1 and the tape path, its CLI tests and scripts).
set -uo pipefail
. "$(dirname "$0")/common.sh"
cd $W/tree
q=$W/results/harness
mkdir -p $q
tcc=$(command -v tcc || true)
( time $LOCK timeout -k 15 540 bash -c "time taskset -c 2 $W/compiler-head measure-tier1-programs --check-code-size --tape --runs 11 --clang clang ${tcc:+--tcc $tcc} --sqlite $SQLITE --speedtest $O/inputs --lua $LUA --scripts $O/scripts/lua --directory /tmp" ) > $q/tier1-programs.log 2>&1
echo "measure-tier1-programs status $?" >> $q/status.log
[ -d build/sqlite ] || bash tools/ci/fetch-sqlite.sh build/sqlite > $q/fetch-sqlite.log 2>&1
d=$(mktemp -d $T/test-sqlite.XXXXXX)
mkdir "$d/scripts" "$d/tests"
cp tests/sqlite/*.sql "$d/scripts/"
cp build/sqlite/test/*.sql "$d/tests/"
( time $LOCK timeout -k 15 540 $W/compiler-head test-sqlite --clang clang --sqlite $SQLITE --tests "$d/tests" --scripts "$d/scripts" --directory "$d" ) > $q/test-sqlite.log 2>&1
echo "test-sqlite status $?" >> $q/status.log
rm -rf "$d"
echo harness-done >> $q/status.log
