#!/bin/bash
# vbuild.sh ARM DRIVER "SEEDS" OUT [stores]: the four programs from DRIVER at the placements of these seeds, with "stores" also with 0 to 3 stores without a purpose in each prologue
set -u; S=/tmp/claude-0/s/038137940478/scratchpad; I=$S/wf-inputs; Q=$I/corpus/sqlite; arm=$1; drv=$2; seeds=$3; O=$4; mkdir -p $O
. $S/rad-flags.sh; sq=(-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$Q"); lua=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX '-Dluai_makeseed(L)=0x5eedu'); B=$S/step0/blake
one() { local s=$1 d; d=$(mktemp -d /dev/shm/vb.XXXX); export WF_PROTO_GAPS=$s; [ "$2" != stores ] || export WF_PROTO_STORES=$s
  (cd $I/raddebugger/build && $drv -O2 "${rad[@]}" -c ../src/linker/lnk.c -o $d/link.o 2>/dev/null && $drv -O2 "${rad[@]}" -c ../src/radbin/radbin_main.c -o $d/rad.o 2>/dev/null) || echo "FAIL rad $s"
  $drv -O2 "${sq[@]}" -c $Q/sqlite3.c -o $d/sqlite3.o && $drv -O2 "${sq[@]}" -c $S/step0/in/speedtest1.c -o $d/speedtest1.o || echo "FAIL sqlite $s"
  for f in $I/lua/src/*.c; do n=$(basename $f .c); [ $n = luac ] || $drv -O2 "${lua[@]}" -c $f -o $d/lua_$n.o || echo "FAIL $n $s"; done
  clang -no-pie $d/link.o $B/blake3*unix.o -o $O/$arm.link.$s -lpthread -lm -lrt -ldl; clang -no-pie $d/rad.o -o $O/$arm.rad.$s -lpthread -lm -lrt -ldl
  clang -no-pie $d/sqlite3.o $d/speedtest1.o -o $O/$arm.st.$s -lm; clang -no-pie $d/lua_*.o -o $O/$arm.lua.$s -lm -ldl; rm -rf $d; }
for s in $seeds; do while [ $(jobs -rp | wc -l) -ge 4 ]; do wait -n; done; one $s ${5:-none} & done; wait
