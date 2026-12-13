#!/bin/bash
# inputs.sh COMPILER: the gate's inputs (buster#4359) and their link-foreign arguments: the small objects
# benchmark-foreign-gc keeps, a static hello against libc.a, and objects of many sections (one function a section,
# compiled by gcc). As buster-performance's link-foreign-headers-2924-2026-12-07/inputs.sh made them.
cd ~/buster-fast-bench/4359-claude || exit 1
export EXCLUSIVE_OWNER=claude-4359 EXCLUSIVE_TITLE='GitHub issue #4359' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4359
compiler=$1
mkdir -p inputs gcdir
if ! ls gcdir/*/gc_all_*_u*.o > /dev/null 2>&1; then
    ~/buster-fast-bench/exclusive.sh timeout -k 5 600 taskset -c 2 ./compiler-$compiler benchmark-foreign-gc --counts 4096 --only all --runs 1 --directory $PWD/gcdir --keep > inputs/gc.log 2>&1
fi
ls gcdir/*/gc_all_*_u*.o | wc -l > inputs/small.count
echo "-static -o /tmp/claude-4359-out-small $(ls gcdir/*/gc_all_*_u*.o | tr '\n' ' ')" > inputs/small.args
f() { gcc -print-file-name=$1; }
printf '#include <stdio.h>\nint main(void) { printf("hello %%d\\n", 42); return 0; }\n' > inputs/hello.c
gcc -O2 -c -o inputs/hello.o inputs/hello.c || exit 1
echo "-static -o /tmp/claude-4359-out-hello $(f crt1.o) $(f crti.o) $(f crtbeginT.o) inputs/hello.o --start-group $(f libgcc.a) $(f libgcc_eh.a) $(f libc.a) --end-group $(f crtend.o) $(f crtn.o)" > inputs/hello.args
for unit in 0 1 2 3; do
    {
        for i in $(seq 0 9999); do echo "int f${unit}_$i(int x) { return x + $i; }"; done
        [ $unit = 0 ] && echo "void _start(void) { }"
    } > inputs/many$unit.c
    gcc -O1 -ffunction-sections -c -o inputs/many$unit.o inputs/many$unit.c || exit 1
done
echo "-static -o /tmp/claude-4359-out-many inputs/many0.o inputs/many1.o inputs/many2.o inputs/many3.o" > inputs/many.args
readelf -hW inputs/many0.o | grep 'Number of section' > inputs/many.txt
ls -la inputs/*.o >> inputs/many.txt
gcc --version | head -1 >> inputs/many.txt
echo done > inputs/done
