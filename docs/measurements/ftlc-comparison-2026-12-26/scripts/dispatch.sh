#!/bin/bash
# dispatch.sh: Lua by buster-wf-opt -O2 as it is (one) and with luaV_execute's jumps to its only indirect jump replaced by that jump
# (each), in 3 link orders x 4 paddings in front of the code.
S=/tmp/claude-0/s/848372609276/scratchpad; K=$S/kit; L=$S/inputs/wf/lua/src; O=$K/obj/buster-O2; mkdir -p $K/disp $S/dispobj
mapfile -t U < <(ls $L/*.c | grep -v '/luac.c$'); n=${#U[@]}
order() { local i; case $1 in 0) printf '%s\n' "${U[@]}";; 1) for ((i=n-1;i>=0;i--)); do echo "${U[i]}"; done;; 2) for ((i=0;i<n;i++)); do echo "${U[(i*10+5)%n]}"; done;; esac; }
for p in 0 16 32 48; do printf '.text\n.p2align 6\n.space %d, 0xcc\n.section .note.GNU-stack,"",@progbits\n' $p > $S/dispobj/pad$p.s; clang -c $S/dispobj/pad$p.s -o $S/dispobj/pad$p.o; done
python3 -I $S/cg/patchjmp.py $O/lvm.lua.o $S/dispobj/lvm.lua.o luaV_execute
v=0; for o in 0 1 2; do for p in 0 16 32 48; do v=$((v+1)); f=$(order $o | sed "s|$L/\(.*\)\.c|$O/\1.lua.o|")
  clang -static $S/dispobj/pad$p.o $f -o $K/disp/lua.one.$v -lm; clang -static $S/dispobj/pad$p.o ${f/$O\/lvm.lua.o/$S/dispobj/lvm.lua.o} -o $K/disp/lua.each.$v -lm; done; done
for a in one each; do for v in $(seq 12); do r=ok; for t in arithmetic calls closures strings tables; do $K/disp/lua.$a.$v $K/src/scripts/$t.lua 2>&1 | cmp -s - $S/out/lua.$t.ref || r=WRONG-$t; done; echo "$a $v $r $(nm $K/disp/lua.$a.$v | grep ' luaV_execute$' | cut -c1-16)"; done; done
