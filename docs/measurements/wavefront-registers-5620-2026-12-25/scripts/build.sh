#!/bin/bash
# build.sh DRIVER DIR: the four programs' objects from DRIVER -O2, with the dump of each unit (WF_COUNT_OUT), and the linked programs in DIR
set -eu
drv=$1; o=$2; S=/tmp/claude-0/s/038137940478/scratchpad; I=$S/wf-inputs; Q=$I/corpus/sqlite; mkdir -p "$o"; o=$(cd "$o" && pwd)
. $S/rad-flags.sh; sq=(-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$Q"); lua=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX '-Dluai_makeseed(L)=0x5eedu')
cc() { local n=$1 s=0; shift; [ -z "${WEIGHTS:-}" ] || export WF_PROTO_WEIGHTS=$WEIGHTS/$n.weights; WF_COUNT_OUT=$o/$n.dump "$drv" -O2 --opt-verify "$@" -o "$o/$n.o" > "$o/$n.msg" 2>&1 || s=$?; [ $s = 0 ] || { echo "$n exit $s: $(head -3 "$o/$n.msg")"; return 1; }; }
(cd $I/raddebugger/build && cc link "${rad[@]}" -c ../src/linker/lnk.c) & p1=$!
(cd $I/raddebugger/build && cc rad "${rad[@]}" -c ../src/radbin/radbin_main.c) & p2=$!
(cc sqlite3 "${sq[@]}" -c $Q/sqlite3.c; cc speedtest1 "${sq[@]}" -c $S/step0/in/speedtest1.c) & p3=$!
(for f in $I/lua/src/*.c; do n=$(basename $f .c); [ $n = luac ] || cc lua_$n "${lua[@]}" -c $f; done) & p4=$!
wait $p1; wait $p2; wait $p3; wait $p4
[ -e $S/step0/blake/done ] || { mkdir -p $S/step0/blake; (cd $S/step0/blake && for s in $(find $I/raddebugger/src -name "blake3*unix.S"); do clang -c $s; done; touch done); }
[ "${LINK:-1}" = 0 ] || {
clang -no-pie "$o/link.o" $S/step0/blake/blake3*unix.o -o $o/link -lpthread -lm -lrt -ldl; clang -no-pie "$o/rad.o" -o $o/rad -lpthread -lm -lrt -ldl
clang -no-pie "$o/sqlite3.o" "$o/speedtest1.o" -o $o/st -lm; clang -no-pie "$o"/lua_*.o -o $o/lua -lm -ldl; }
