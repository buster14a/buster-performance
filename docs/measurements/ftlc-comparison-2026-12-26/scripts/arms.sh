#!/bin/bash
# arms.sh ARM: builds ARM's binary of every program into $K/bin/PROGRAM.ARM. Everything links statically.
S=/tmp/claude-0/s/848372609276/scratchpad; K=$S/kit; B=$S/buster-build; Q=$S/inputs/wf/corpus/sqlite; L=$S/inputs/wf/lua/src; a=$1; O=$K/obj/$a; mkdir -p $O $K/bin
SF="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$Q"; LF="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX -Dluai_makeseed(L)=0x5eedu"
LU=$(ls $L/*.c | grep -v '/luac.c$')
say() { echo "$a $1 $2"; }
case $a in
  ftlc-*) case $a in
      ftlc-O0) f="-O0 -march=x86-64";; ftlc-O3) f="-O3 -march=x86-64";; ftlc-O3v3) f="-O3";; ftlc-O3z) f="-O3 -march=znver5";; esac
    C="$S/bin/ftlc -w $f"
    $C $SF $Q/sqlite3.c $K/src/speedtest1.c -o $K/bin/speedtest1.$a 2> $O/speedtest1.log && say speedtest1 ok || say speedtest1 FAIL
    $C ${LF/ -Dluai_makeseed(L)=0x5eedu/} '-Dluai_makeseed(L)=0x5eedu' $LU -o $K/bin/lua.$a 2> $O/lua.log && say lua ok || say lua FAIL
    $C -ffp-contract=off -I$K/src $K/src/array_loops.c $K/src/array_loops_harness.c -o $K/bin/al.$a 2> $O/al.log && say al ok || say al FAIL
    $C -I$K/src $K/src/track2_plain.c $K/src/track2_plain_nofma.c $K/src/track2_legality.c $K/src/track2_c17_static.c $K/src/track2_hand.c $K/src/track2_hand_nofma.c $K/src/track2_harness.c -o $K/bin/t2.$a 2> $O/t2.log && say t2 ok || say t2 FAIL;;
  *) case $a in
      buster-O0) C="$B/buster-wf-cc -w";; buster-O2) C="$B/buster-wf-opt --wf-opt -O2 --opt-strict -w";; buster-O2z) C="$B/buster-wf-opt --wf-opt -O2 --opt-strict -march=znver5 -w";;
      clang-O2) C="clang -w -O2";; clang-O3) C="clang -w -O3";; clang-O2lto) C="clang -w -O2 -flto";; clang-O3z) C="clang -w -O3 -march=znver5";; gcc-O2) C="gcc-14 -w -O2";; gcc-O3z) C="gcc-14 -w -O3 -march=znver5";; esac
    NF=-ffp-contract=off; case $a in buster-*) NF=;; esac
    k="-static"; case $a in clang-O2lto) k="-static -flto -fuse-ld=lld";; esac; LD="clang $k"; case $a in gcc-*) LD="gcc-14 -static";; esac
    ( $C $SF -c $Q/sqlite3.c -o $O/sqlite3.o && $C $SF -c $K/src/speedtest1.c -o $O/speedtest1.o && $LD $O/sqlite3.o $O/speedtest1.o -o $K/bin/speedtest1.$a -lm ) 2> $O/speedtest1.log && say speedtest1 ok || say speedtest1 FAIL
    r=ok; : > $O/lua.log; for u in $LU; do $C ${LF/ -Dluai_makeseed(L)=0x5eedu/} '-Dluai_makeseed(L)=0x5eedu' -c $u -o $O/$(basename $u .c).lua.o 2>> $O/lua.log || r=FAIL; done; $LD $O/*.lua.o -o $K/bin/lua.$a -lm 2>> $O/lua.log || r=FAIL; say lua $r
    ( $C $NF -I$K/src -c $K/src/array_loops.c -o $O/al.o && clang -O2 -w -I$K/src -c $K/src/array_loops_harness.c -o $O/alh.o && $LD $O/al.o $O/alh.o -o $K/bin/al.$a -lm ) 2> $O/al.log && say al ok || say al FAIL
    ( for u in track2_plain track2_legality track2_c17_static; do $C -I$K/src -c $K/src/$u.c -o $O/$u.o || exit 1; done; $C $NF -I$K/src -c $K/src/track2_plain_nofma.c -o $O/plain_nofma.o && clang -O3 -march=znver5 -w -I$K/src -c $K/src/track2_hand.c -o $O/hand.o && clang -O3 -march=znver5 -ffp-contract=off -w -I$K/src -c $K/src/track2_hand_nofma.c -o $O/hand_nofma.o && clang -O2 -w -I$K/src -c $K/src/track2_harness.c -o $O/t2h.o && $LD $O/track2_plain.o $O/track2_legality.o $O/track2_c17_static.o $O/plain_nofma.o $O/hand.o $O/hand_nofma.o $O/t2h.o -o $K/bin/t2.$a -lm ) 2> $O/t2.log && say t2 ok || say t2 FAIL;;
esac
