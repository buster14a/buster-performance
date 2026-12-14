#!/bin/bash
# inputs.sh: the gate's inputs as in buster-performance's foreign-reports-3453-2026-12-07/inputs.sh: 4,097 kept objects
# of nine sections (benchmark-foreign-gc --keep), a static hello, and four objects of 10,012 sections. Under the lock.
cd ~/buster-fast-bench/4393-claude || exit 1
mkdir -p inputs gcdir
f() { gcc -print-file-name=$1; }
taskset -c 2 ./compiler-main benchmark-foreign-gc --counts 4096 --only all --runs 1 --keep --directory gcdir > inputs/gc.log 2>&1 || exit 1
echo "-static -o /tmp/claude-opus-4393-out-small $(ls gcdir/*/gc_all_4096_u*.o | tr '\n' ' ')" > inputs/small.args
printf '#include <stdio.h>\nint main(void) { printf("hello %%d\\n", 42); return 0; }\n' > inputs/hello.c
gcc -O2 -c -o inputs/hello.o inputs/hello.c || exit 1
echo "-static -o /tmp/claude-opus-4393-out-hello $(f crt1.o) $(f crti.o) $(f crtbeginT.o) inputs/hello.o --start-group $(f libgcc.a) $(f libgcc_eh.a) $(f libc.a) --end-group $(f crtend.o) $(f crtn.o)" > inputs/hello.args
for unit in 0 1 2 3; do
    {
        for i in $(seq 0 9999); do echo "int f${unit}_$i(int x) { return x + $i; }"; done
        [ $unit = 0 ] && echo "void _start(void) { }"
    } > inputs/many$unit.c
    gcc -O1 -ffunction-sections -c -o inputs/many$unit.o inputs/many$unit.c || exit 1
done
echo "-static -o /tmp/claude-opus-4393-out-many inputs/many0.o inputs/many1.o inputs/many2.o inputs/many3.o" > inputs/many.args
readelf -hW inputs/many0.o | grep 'Number of section' > inputs/many.txt
ls gcdir/*/gc_all_4096_u*.o | wc -l >> inputs/many.txt
readelf -hW $(ls gcdir/*/gc_all_4096_u0.o) | grep 'Number of section' >> inputs/many.txt
echo done > inputs/done
