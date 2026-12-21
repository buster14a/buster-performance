#!/usr/bin/env bash
# T3.1 trip counts (#4969): preprocess, census, instrument (tools/wavefront/wf_t3_trips.c), build and run
# speedtest1 (SQLite 3.53.2, wf_opt_bench's flags and arguments) and Lua 5.4.8 on tests/wavefront/lua/*.lua.
# REPO: buster checkout with build/wf_opt_b1_test, build/wf_t3_trips and build/wf_t3_trips_rt.o; INPUTS: fetch-wavefront.sh's
# directory; SPEEDTEST: speedtest1.c (README.md has its source and SHA-256); OUT: work directory.
set -euo pipefail
: "${REPO:?}" "${INPUTS:?}" "${SPEEDTEST:?}" "${OUT:?}"
B=$REPO/build/wf_opt_b1_test; T=$REPO/build/wf_t3_trips; W=$OUT; rm -rf $W; mkdir -p $W/sq $W/lua
SQ=$INPUTS/corpus/sqlite; SQF="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQ"
next=0
unit() { # directory source name flags...
    local d=$1 src=$2 name=$3; shift 3
    clang -E -w "$@" $src -o $d/$name.i
    (cd $d && $B --file $name.i --t3-report $d/census.tsv --no-verify -w > $d/$name.b1.log 2>&1)
    next=$(cd $d && $T instrument $name.i census.tsv $next $name.t3.c map.tsv 2>>$d/instrument.log)
    clang -O2 -w -c $d/$name.t3.c -o $d/$name.o
}
unit $W/sq $SQ/sqlite3.c sqlite3 $SQF
unit $W/sq $SPEEDTEST speedtest1 $SQF
clang -no-pie $W/sq/sqlite3.o $W/sq/speedtest1.o $REPO/build/wf_t3_trips_rt.o -o $W/sq/speedtest1 -lm -ldl
(cd $W/sq && rm -f st.db* && WF_T3_OUT=$W/sq/counts.tsv ./speedtest1 --verify --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 st.db > run.out 2>&1)
L=$INPUTS/lua/src
for f in $L/*.c; do n=$(basename $f .c); [ $n = luac ] && continue; unit $W/lua $f $n -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX; done
clang $W/lua/*.o $REPO/build/wf_t3_trips_rt.o -o $W/lua/lua -lm -ldl
for s in $REPO/tests/wavefront/lua/*.lua; do (cd $REPO/tests/wavefront/lua && WF_T3_OUT=$W/lua/counts.tsv $W/lua/lua $s > $W/lua/$(basename $s).out 2>&1); done
touch $W/lua/counts.tsv
$T report $W/sq/map.tsv $W/sq/counts.tsv > $W/sq/report.txt
$T report $W/lua/map.tsv $W/lua/counts.tsv > $W/lua/report.txt
tail -n 8 $W/sq/report.txt
