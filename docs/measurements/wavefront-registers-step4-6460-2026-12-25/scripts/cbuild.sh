#!/bin/bash
# cbuild.sh: Lua of main (T) and head (H) at 12 placements, with N stores without a purpose in luaD_precall, and with the other one's ldo.o
set -u; S=/tmp/claude-0/s/038137940478/scratchpad; I=$S/wf-inputs; O=$S/step4/vb/calls; rm -rf $O; mkdir -p $O; lua=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX '-Dluai_makeseed(L)=0x5eedu')
one() { local s=$1 d f n a k; d=$(mktemp -d /dev/shm/cb.XXXX); export WF_PROTO_GAPS=$s WF_PROTO_FUNC=luaD_precall
  for a in T H; do drv=$S/step4/opt-v$([ $a = T ] && echo m || echo h); mkdir $d/$a
    for f in $I/lua/src/*.c; do n=$(basename $f .c); [ $n = luac ] || WF_PROTO_FUNC_STORES=0 $drv -O2 "${lua[@]}" -c $f -o $d/$a/$n.o || echo "FAIL $n $s"; done
    for k in $([ $a = T ] && echo 2 4 8 || echo 1 2 3 4); do WF_PROTO_FUNC_STORES=$k $drv -O2 "${lua[@]}" -c $I/lua/src/ldo.c -o $d/ldo.$a$k; done; done
  link() { local out=$1 base=$2 ldo=$3 l=() o; for o in $d/$base/*.o; do case $o in */ldo.o) l+=($ldo);; *) l+=($o);; esac; done; for o in "${l[@]}"; do case $o in *.o) ;; *) cp $o $o.o;; esac; done; l=("${l[@]/#/}"); local m=(); for o in "${l[@]}"; do case $o in *.o) m+=($o);; *) m+=($o.o);; esac; done; clang -no-pie "${m[@]}" -o $O/$out.lua.$s -lm -ldl; }
  link T0 T $d/T/ldo.o; link H0 H $d/H/ldo.o; for k in 2 4 8; do link T$k T $d/ldo.T$k; done; for k in 1 2 3 4; do link H$k H $d/ldo.H$k; done; link TL T $d/H/ldo.o; link HL H $d/T/ldo.o; rm -rf $d; }
for s in 1 2 3 4 5 6 7 8 9 10 11 12; do while [ $(jobs -rp | wc -l) -ge 4 ]; do wait -n; done; one $s & done; wait; ls $O | wc -l
