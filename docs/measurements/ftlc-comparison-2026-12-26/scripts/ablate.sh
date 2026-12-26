#!/bin/bash
# ablate.sh NAME MASK: SQLite+speedtest1 and Lua (two unit orders each) by the ablation build with MASK's families off; checks the output.
S=/tmp/claude-0/s/848372609276/scratchpad; K=$S/kit; Q=$S/inputs/wf/corpus/sqlite; L=$S/inputs/wf/lua/src; n=$1; mkdir -p $K/abl; export FTLC_ABLATE=$2
SF="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$Q"; LF="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX"
U=$(ls $L/*.c | grep -v '/luac.c$'); V=$(ls -r $L/*.c | grep -v '/luac.c$'); C="$S/ftlc-ablate/build/ablate -w -O3 -march=x86-64"
r=ok; $C $SF $Q/sqlite3.c $K/src/speedtest1.c -o $K/abl/speedtest1.$n.0 2> $K/abl/$n.log && $C $SF $K/src/speedtest1.c $Q/sqlite3.c -o $K/abl/speedtest1.$n.1 2>> $K/abl/$n.log || r=REFUSED
$C $LF '-Dluai_makeseed(L)=0x5eedu' $U -o $K/abl/lua.$n.0 2>> $K/abl/$n.log && $C $LF '-Dluai_makeseed(L)=0x5eedu' $V -o $K/abl/lua.$n.1 2>> $K/abl/$n.log || r=REFUSED
for v in 0 1; do $K/abl/speedtest1.$n.$v --size 1 --verify --testset main :memory: 2>/dev/null | grep -q "111130 1e792c9db61996c477b8ab5ce2d690052e8dae74824a430a" || r=WRONG-sqlite
  for s in arithmetic calls closures strings tables; do $K/abl/lua.$n.$v $K/src/scripts/$s.lua 2>&1 | cmp -s - $S/out/lua.$s.ref || r=WRONG-$s; done; done
echo "$n $2 $r $(stat -c %s $K/abl/speedtest1.$n.0) $(stat -c %s $K/abl/lua.$n.0)"
