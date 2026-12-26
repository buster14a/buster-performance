#!/bin/bash
# seeds.sh: 14 arms, each built with seeds 1 to 8 (FTLC_SEED), SQLite+speedtest1 and Lua in one unit order; checks each program's output.
S=/tmp/claude-0/s/848372609276/scratchpad; K=$S/kit; Q=$S/inputs/wf/corpus/sqlite; L=$S/inputs/wf/lua/src; mkdir -p $K/inl
SF="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$Q"; LF="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX"; U=$(ls $L/*.c | grep -v '/luac.c$')
while read n m x; do export FTLC_INLINE_MAX=$x; for s in 1 2 3 4 5 6 7 8; do export FTLC_ABLATE=$m FTLC_SEED=$s; r=ok; C="$S/ftlc-ablate/build/ablate6 -w -O3 -march=x86-64 "
  $C $SF $Q/sqlite3.c $K/src/speedtest1.c -o $K/inl/speedtest1.$n.$s 2> $K/inl/$n.$s.log && $C $LF '-Dluai_makeseed(L)=0x5eedu' $U -o $K/inl/lua.$n.$s 2>> $K/inl/$n.$s.log || r=REFUSED
  $K/inl/speedtest1.$n.$s --size 1 --verify --testset main :memory: 2>/dev/null | grep -q "111130 1e792c9db61996c477b8ab5ce2d690052e8dae74824a430a" || r=WRONG-sqlite
  for t in arithmetic calls closures strings tables; do $K/inl/lua.$n.$s $K/src/scripts/$t.lua 2>&1 | cmp -s - $S/out/lua.$t.ref || r=WRONG-$t; done
  echo "$n $s $r $(stat -c %s $K/inl/speedtest1.$n.$s) $(stat -c %s $K/inl/lua.$n.$s)"; done; done < $K/arms-inl.txt
