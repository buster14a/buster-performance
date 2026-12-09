#!/bin/bash
cd "$(dirname "$0")"; B=/home/user/buster/build/tapehunt/compiler-release
d=$(mktemp -d ${TMPDIR:-/tmp}/tls.XXXXXX)
BUSTER_TEST_TAPE_BAILS=$d/bails $B -c -w -fPIC -DLIB pic-tls-initial-exec.c -o $d/lib.t.o; [ -s $d/bails ] && cat $d/bails
$B --no-tape -c -fPIC -DLIB pic-tls-initial-exec.c -o $d/lib.n.o
clang -c -fPIC -DLIB pic-tls-initial-exec.c -o $d/lib.c.o
clang pic-tls-initial-exec.c -o $d/main -ldl
for k in t n c; do
  clang -shared $d/lib.$k.o -o $d/lib$k.so
  echo "$k: $($d/main $d/lib$k.so 2>&1 | sed "s|$d/||g")   relocs: $(readelf -rW $d/lib.$k.o | grep -o 'R_X86_64_\(GOTTPOFF\|TLSGD\|TLSLD\|TPOFF32\)' | sort | uniq -c | tr -s ' \n' ' ')  $(readelf -d $d/lib$k.so | grep -o STATIC_TLS)"
done
rm -rf $d
