#!/bin/bash
# tiny.sh: what a process costs before and after its compile: -c of a one-function unit by the product, 200 runs.
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
printf 'int f(int a)\n{\n    return a + 1;\n}\n' > /dev/shm/3743-tiny.c
echo "== product, one-function unit"
taskset -c 2 perf stat -r 200 -e task-clock,cycles:u,instructions:u,cycles:k,instructions:k,page-faults tree-main/build/compiler -c /dev/shm/3743-tiny.c -o /dev/shm/3743-tiny.o 2>&1 | tail -12
echo "== /bin/true (a process's floor)"
taskset -c 2 perf stat -r 200 -e task-clock,cycles:u,instructions:u,cycles:k,instructions:k,page-faults /bin/true 2>&1 | tail -12
echo "== a static empty program"
printf 'int main(void) { return 0; }\n' > /dev/shm/3743-empty.c
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
$clang -O2 -static /dev/shm/3743-empty.c -o /dev/shm/3743-empty
taskset -c 2 perf stat -r 200 -e task-clock,cycles:u,instructions:u,cycles:k,instructions:k,page-faults /dev/shm/3743-empty 2>&1 | tail -12
echo "== strace -c of the one-function compile"
strace -c -f tree-main/build/compiler -c /dev/shm/3743-tiny.c -o /dev/shm/3743-tiny.o 2>&1 | head -40
echo "== strace of sqlite3.c's compile: syscall counts"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
strace -c -f tree-main/build/compiler -c --predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c -o /dev/shm/3743-tiny.o 2>&1 | head -40
rm -f /dev/shm/3743-tiny.c /dev/shm/3743-tiny.o /dev/shm/3743-empty.c /dev/shm/3743-empty
