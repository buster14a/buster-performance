#!/bin/sh
# One changed instruction in each kernel and arm, and one in each tile, must make `bench check` name that row and no other. $1 is build.sh's folder.
cd "$1"; seen=0; all=0
for w in 512 256; do for k in axpy dot poly mix; do for a in sse vex vz up; do
    f=${k}_${w}_$a; all=$((all + 1))
    awk -v f="$f:" '$0 == f {p = 1} p && !d && /(addss|addsd)/ {sub(/add/, "sub"); d = 1} {print}' kernels.S > bad.S
    clang -march=x86-64-v4 -c bad.S -o bad.o && clang -static bad.o tile_0-0.o tile_16-0.o tile_32-0.o tile_48-0.o bench.o -lm -o bad
    got=$(./bad check | grep -c "is wrong"); name=$(./bad check | grep "is wrong" | awk '{print $1 "_" $2}' | grep -cE "^$k$w"_"($a|even|late)$")
    [ "$got" -gt 0 ] && [ "$got" = "$name" ] && seen=$((seen + 1)) || echo "$f: $got rows wrong, $name its own"
done; done; done
for s in 0 16 32 48; do all=$((all + 1)); sed "0,/wide_spills+$s(/s//wide_spills+$((s + 64))(/" tile_$s.s > bad.s; clang -march=x86-64-v4 -c bad.s -o bad.o
    set -- 0 16 32 48; objs=; for t; do [ $t = $s ] && objs="$objs bad.o" || objs="$objs tile_$t-0.o"; done
    clang -static kernels-0.o $objs bench.o -lm -o bad; [ "$(./bad check | grep "is wrong")" = "tile $s is wrong" ] && seen=$((seen + 1)) || echo "tile $s unseen"; done
rm -f bad bad.*; echo "$seen of $all planted errors seen"
