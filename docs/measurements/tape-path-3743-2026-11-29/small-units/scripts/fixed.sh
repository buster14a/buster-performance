#!/bin/bash
# fixed.sh: what a process costs before it compiles anything: an empty unit (and a unit of one function) by each
# compiler, 300 runs each on CPU 2, with the comparison's flags for musl. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
CMP=~/buster-fast-bench/compare-claude-hlhm2c
B=$CMP/tree/build/compiler
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
MUSL=$C/libc/musl; MUSLGEN=$C/musl-generated
MF="-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include"
T=/tmp/3743-fixed; rm -rf $T; mkdir -p $T; cd $T
: > empty.c
printf 'int f(int a, int b)\n{\n    return a + b;\n}\n' > one.c
E=task-clock,cycles:u,instructions:u,cycles:k,instructions:k,page-faults,branch-misses:u
run() { echo "== $1"; shift; taskset -c 2 perf stat -r 300 -e $E -- "$@" 2>&1 | grep -E "task-clock|cycles|instructions|faults|branch|elapsed" | sed 's/ *#.*//' | cut -c1-90; }
run "true (a static process that does nothing: /bin/true is dynamic, so buster's own --version)" $B --version
run "tcc, an empty unit" /usr/bin/tcc -c empty.c -o e.o
run "tcc, one function" /usr/bin/tcc -c one.c -o e.o
run "buster --tape, an empty unit" $B --tape -c empty.c -o e.o
run "buster --tape, one function" $B --tape -c one.c -o e.o
run "buster (direct), an empty unit" $B -c empty.c -o e.o
run "buster (direct), one function" $B -c one.c -o e.o
run "buster --no-direct, one function" $B --no-direct -c one.c -o e.o
run "buster --tape, an empty unit, musl's flags" $B --tape $MF -c empty.c -o e.o
run "tcc, an empty unit, musl's flags" /usr/bin/tcc ${MF/-std=c99 /} -c empty.c -o e.o
run "clang -O0, one function" /usr/bin/clang -O0 -c one.c -o e.o
echo "== the system calls of buster --tape on an empty unit"
strace -f -c -o strace-tape.txt $B --tape -c empty.c -o e.o; head -30 strace-tape.txt
strace -o strace-tape-full.txt $B --tape -c empty.c -o e.o; grep -cE "^mmap|^munmap|^madvise|^brk|^mprotect" strace-tape-full.txt; grep -E "^mmap|^madvise|^munmap" strace-tape-full.txt | head -60
echo "== the system calls of tcc on an empty unit"
strace -c -o strace-tcc.txt /usr/bin/tcc -c empty.c -o e.o; head -25 strace-tcc.txt
cp strace-*.txt $W/ 2>/dev/null
cd /; rm -rf $T
