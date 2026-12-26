#!/bin/bash
# fp.sh: clang -O2 with and without frame pointers, SQLite+speedtest1 (2 link orders x 3 alignments) and Lua (3 orders x 2 alignments).
S=/tmp/claude-0/s/848372609276/scratchpad; K=$S/kit; Q=$S/inputs/wf/corpus/sqlite; L=$S/inputs/wf/lua/src; mkdir -p $K/fp $S/fpobj
SF="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$Q"; LF="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX"
mapfile -t U < <(ls $L/*.c | grep -v '/luac.c$'); n=${#U[@]}
order() { local i; case $1 in 0) printf '%s\n' "${U[@]}";; 1) for ((i=n-1;i>=0;i--)); do echo "${U[i]}"; done;; 2) for ((i=0;i<n;i++)); do echo "${U[(i*10+5)%n]}"; done;; esac; }
for a in nofp fp; do [ $a = fp ] && X="-fno-omit-frame-pointer -mno-omit-leaf-frame-pointer" || X="-fomit-frame-pointer"; v=0
  for al in 16 32 64; do O=$S/fpobj/$a.$al; mkdir -p $O; C="clang -w -O2 -march=x86-64 -falign-functions=$al $X"
    $C $SF -c $Q/sqlite3.c -o $O/sqlite3.o & $C $SF -c $K/src/speedtest1.c -o $O/speedtest1.o & wait
    clang -static $O/sqlite3.o $O/speedtest1.o -o $K/fp/speedtest1.$a.$((v+1)) -lm; clang -static $O/speedtest1.o $O/sqlite3.o -o $K/fp/speedtest1.$a.$((v+2)) -lm; v=$((v+2)); done
  v=0; for al in 16 64; do O=$S/fpobj/$a.$al; C="clang -w -O2 -march=x86-64 -falign-functions=$al $X"
    printf '%s\n' "${U[@]}" | xargs -P4 -I{} sh -c "$C $LF '-Dluai_makeseed(L)=0x5eedu' -c {} -o $O/\$(basename {} .c).lua.o"
    for o in 0 1 2; do v=$((v+1)); clang -static $(order $o | sed "s|$L/\(.*\)\.c|$O/\1.lua.o|") -o $K/fp/lua.$a.$v -lm; done; done
  for v in 1 2 3 4 5 6; do r=ok; $K/fp/speedtest1.$a.$v --size 1 --verify --testset main :memory: 2>/dev/null | grep -q "111130 1e792c9db61996c477b8ab5ce2d690052e8dae74824a430a" || r=WRONG-sqlite
    for t in arithmetic calls closures strings tables; do $K/fp/lua.$a.$v $K/src/scripts/$t.lua 2>&1 | cmp -s - $S/out/lua.$t.ref || r=WRONG-$t; done; echo "$a $v $r"; done; done
