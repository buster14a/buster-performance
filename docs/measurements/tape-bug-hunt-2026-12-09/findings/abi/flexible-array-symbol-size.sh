#!/bin/bash
# prints the program's output with the library built by tape (t), --no-tape (n) and clang (c)
cd "$(dirname "$0")"; B=/home/user/buster/build/tapehunt/compiler-release
d=$(mktemp -d ${TMPDIR:-/tmp}/fam.XXXXXX)
BUSTER_TEST_TAPE_BAILS=$d/bails $B -c -w -fPIC -DLIB flexible-array-symbol-size.c -o $d/lib.t.o; [ -s $d/bails ] && cat $d/bails
$B --no-tape -c -fPIC -DLIB flexible-array-symbol-size.c -o $d/lib.n.o
clang -c -fPIC -DLIB flexible-array-symbol-size.c -o $d/lib.c.o
clang -c -fno-pic flexible-array-symbol-size.c -o $d/main.o
for k in t n c; do
  clang -shared $d/lib.$k.o -o $d/lib$k.so && clang -no-pie $d/main.o $d/lib$k.so -o $d/m$k && echo "$k: $($d/m$k)   $(readelf -sW $d/lib.$k.o | grep ' fam$')"
done
rm -rf $d
