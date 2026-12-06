#!/bin/bash
# params.sh TREE: the tape path's answer, without -w, for attributes on parameters and the type name's own.
set -uo pipefail
. "$(dirname "$0")/common.sh"
C=$W/$1/build/compiler
D=$W/params-$1
mkdir -p $D
cases=(
  'd1|void d1(__attribute__((noinline)) int x);\nlong run(long x) { return x; }'
  'p1|long run(long x) { void *p = (void *)0; return x + (p ? ((long (*)(__attribute__((noinline)) long))p)(1) : 0); }'
  'p2|long run(long x) { void *p = (void *)0; return x + (p ? ((long (*)(long __attribute__((unused))))p)(1) : 0); }'
  'p3|long run(long x) { void *p = (void *)0; return x + (p ? ((long (* __attribute__((may_alias)))(long))p)(1) : 0); }'
  'p4|long run(long x) { void *p = (void *)0; return x + (p ? ((long (* __attribute__((may_alias)))(__attribute__((noinline)) long))p)(1) : 0); }'
  's1|long run(long x) { return x + (long)sizeof(struct { int a __attribute__((aligned(8))); }); }'
  's2|long run(long x) { return x + (long)sizeof(__attribute__((packed)) struct { int a; }); }'
  'v1|typedef int v4 __attribute__((vector_size(16)));\nlong run(long x) { return x + (long)sizeof(int __attribute__((vector_size(16)))); }'
  'm1|long run(long x) { return x + (long)sizeof(__attribute__((may_alias)) long); }'
  'n1|long run(long x) { void *p = (void *)0; return x + (p ? ((__attribute__((noreturn)) long (*)(long))p)(1) : 0); }'
)
for c in "${cases[@]}"; do
    name=${c%%|*}
    printf "${c#*|}\n" > $D/$name.c
    rm -f $D/bails.txt $D/o.o
    BUSTER_TEST_TAPE_BAILS=$D/bails.txt $C -c $D/$name.c -o $D/o.o > $D/$name.err 2>&1
    status=$?
    by=$( [ -f $D/o.o ] && readelf -p .comment $D/o.o 2>/dev/null | grep -q 'buster tape' && echo tape || echo full)
    printf '%s\texit %s\t%s\t%s\t%s\n' $name $status $by "$(cut -f1 $D/bails.txt 2>/dev/null | head -1)" "$(grep -c warning $D/$name.err) warnings"
done
