#!/bin/bash
# profile.sh: where a one-lane compile of sqlite3.c spends its user cycles by function, for the full pipeline with
# Tier 0, with Tier 1 and with Tier 1 without lifetimes: 30 compiles a configuration under perf record at one sample a
# 400,009 user cycles (well under the host's 63,300 samples a second), on CPU 2, one lock hold a configuration. The reports
# are by symbol; perf.data is not kept.
set -uo pipefail
. "$(dirname "$0")/common.sh"
one()
{
    name=$1; shift
    out=$R/profile
    mkdir -p $out $T/profile
    snapshot before > $out/$name.hold.log
    for i in $(seq 1 30); do echo "taskset -c 2 $* -c $SQFLAGS $SQLITE/sqlite3.c -o $T/profile/$name.o"; done > $T/profile/$name.list
    taskset -c 2 "$@" -c $SQFLAGS $SQLITE/sqlite3.c -o $T/profile/$name.o > /dev/null 2>&1
    perf record -q -e cycles:u -c 400009 -o $T/profile/$name.data -- bash $T/profile/$name.list > /dev/null 2> $out/$name.record.stderr
    echo "record status $?" >> $out/$name.hold.log
    perf report -i $T/profile/$name.data --stdio --sort symbol -n --percent-limit 0.02 2> /dev/null | grep -v '^$' > $out/$name.symbols.txt
    perf report -i $T/profile/$name.data --stdio --sort dso -n 2> /dev/null | grep -v '^$' > $out/$name.dso.txt
    rm -f $T/profile/$name.data
    snapshot after >> $out/$name.hold.log
}
export -f one snapshot
export R T B SQLITE SQFLAGS
$LOCK timeout -k 15 300 bash -c "one tier0-1 $(words_of tier0) --lanes 1"
$LOCK timeout -k 15 900 bash -c "one tier1-1 $(words_of tier1) --lanes 1"
$LOCK timeout -k 15 900 bash -c "one tier1-nolife-1 $(words_of tier1-nolife) --lanes 1"
echo profile-done
