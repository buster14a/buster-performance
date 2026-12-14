#!/bin/bash
# musl.sh COMPILER OUT: each musl unit compiled with -c; prints "status<TAB>first-bail<TAB>file" (status: silent/loud).
B=/home/user/buster; corpus=$B/build/corpus; musl=$corpus/libc/musl; CC=$1
T=$(mktemp -d)
one() {
  f=$1; n=$(echo $f | md5sum | cut -c1-12)
  out=$(BUSTER_TEST_TAPE_BAILS=$T/$n.b $CC -c -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I $musl/arch/x86_64 -I $musl/arch/generic -I $corpus/musl-generated/obj/src/internal -I $musl/src/include -I $musl/src/internal -I $corpus/musl-generated/obj/include -I $musl/include $f -o $T/$n.o 2>&1); st=$?
  s=silent; { [ $st -ne 0 ] || [ -n "$out" ]; } && s=loud
  printf '%s\t%s\t%s\n' $s "$(cut -f1 $T/$n.b 2>/dev/null | head -1)" "${f#$musl/}"
  rm -f $T/$n.b $T/$n.o
}
export -f one; export T CC musl corpus
ls $musl/src/*/*.c $musl/src/*/x86_64/*.c | xargs -P4 -I{} bash -c 'one {}' | sort -k3 > $2
rm -rf $T
