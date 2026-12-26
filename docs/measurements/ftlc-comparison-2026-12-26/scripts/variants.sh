#!/bin/bash
# variants.sh ARM: SQLite+speedtest1 in 2 link orders and Lua in 3, into $K/run/PROGRAM.ARM.N. ftlc's order is that of its command line.
S=/tmp/claude-0/s/848372609276/scratchpad; K=$S/kit; Q=$S/inputs/wf/corpus/sqlite; L=$S/inputs/wf/lua/src; a=$1; O=$K/obj/$a; mkdir -p $K/run
SF="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$Q"; LF="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX"
mapfile -t U < <(ls $L/*.c | grep -v '/luac.c$'); n=${#U[@]}
order() { local i; case $1 in 0) printf '%s\n' "${U[@]}";; 1) for ((i=n-1;i>=0;i--)); do echo "${U[i]}"; done;; 2) for ((i=0;i<n;i++)); do echo "${U[(i*10+5)%n]}"; done;; esac; }
case $a in
  ftlc-*) case $a in ftlc-O0) f="-O0 -march=x86-64";; ftlc-O3) f="-O3 -march=x86-64";; ftlc-O3v3) f="-O3";; ftlc-O3z) f="-O3 -march=znver5";; esac
    $S/bin/ftlc -w $f $SF $Q/sqlite3.c $K/src/speedtest1.c -o $K/run/speedtest1.$a.0 && $S/bin/ftlc -w $f $SF $K/src/speedtest1.c $Q/sqlite3.c -o $K/run/speedtest1.$a.1
    for v in 0 1 2; do $S/bin/ftlc -w $f $LF '-Dluai_makeseed(L)=0x5eedu' $(order $v) -o $K/run/lua.$a.$v; done;;
  *) k="-static"; LD="clang -static"; case $a in clang-O2lto) LD="clang -static -O2 -flto -fuse-ld=lld";; gcc-*) LD="gcc-14 -static";; esac
    $LD $O/sqlite3.o $O/speedtest1.o -o $K/run/speedtest1.$a.0 -lm && $LD $O/speedtest1.o $O/sqlite3.o -o $K/run/speedtest1.$a.1 -lm
    for v in 0 1 2; do $LD $(order $v | sed "s|$L/\(.*\)\.c|$O/\1.lua.o|") -o $K/run/lua.$a.$v -lm; done;;
esac 2>&1 | head -5; echo "$a $(ls $K/run/*.$a.* 2>/dev/null | wc -l)"
