#!/bin/bash
# link.sh ARM PROGRAM PAD: one executable whose first code is PAD bytes that never run, so that all of the arm's code moves by PAD
S=${WORK:?a directory with the inputs, the builds and zen5.flags}; P=$S/prog; C=$P/obj/common; a=$1; q=$2; n=$3; O=$P/obj/$a; e=$P/exe/$a.$q.$n; p=$C/pad$n.o
[ -e $p ] || { printf '.text\n.p2align 4\n.zero %d, 0xcc\n.section .note.GNU-stack,"",@progbits\n' $n > $C/pad$n.$$.s; clang -c $C/pad$n.$$.s -o $C/pad$n.$$.o && mv $C/pad$n.$$.o $p; }
case $q in
  st) clang -no-pie $p $O/sqlite3.o $O/speedtest1.o -o $e -lm -lpthread;;
  lua) clang -no-pie -Wl,-E $p $O/lua_*.o -o $e -lm -ldl;;
  rad) clang -no-pie $p $O/radbin.o -o $e -lpthread -lm -lrt -ldl;;
  al) clang -no-pie $p $O/al.o $C/alh.o -o $e -lm;;
  t2) clang -no-pie $p $O/t2.o $C/t2h.o $C/plainnf.o $C/leg.o $C/c17.o $C/hand.o $C/handnf.o -o $e -lm;;
esac && echo "ok $a $q $n" || echo "FAIL $a $q $n"
