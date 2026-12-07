#!/bin/bash
# inputs.sh: the gates' inputs and their link-foreign arguments: the kept small objects, a static hello, and objects of
# many sections (one function a section, compiled by gcc).
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
mkdir -p inputs
f() { gcc -print-file-name=$1; }
echo "-static -o /tmp/claude-fable-out-small $(ls gcdir/*/gc_all_*_u*.o | tr '\n' ' ')" > inputs/small.args
printf '#include <stdio.h>\nint main(void) { printf("hello %%d\\n", 42); return 0; }\n' > inputs/hello.c
gcc -O2 -c -o inputs/hello.o inputs/hello.c || exit 1
echo "-static -o /tmp/claude-fable-out-hello $(f crt1.o) $(f crti.o) $(f crtbeginT.o) inputs/hello.o --start-group $(f libgcc.a) $(f libgcc_eh.a) $(f libc.a) --end-group $(f crtend.o) $(f crtn.o)" > inputs/hello.args
for unit in 0 1 2 3; do
    {
        for i in $(seq 0 9999); do echo "int f${unit}_$i(int x) { return x + $i; }"; done
        [ $unit = 0 ] && echo "void _start(void) { }"
    } > inputs/many$unit.c
    gcc -O1 -ffunction-sections -c -o inputs/many$unit.o inputs/many$unit.c || exit 1
done
echo "-static -o /tmp/claude-fable-out-many inputs/many0.o inputs/many1.o inputs/many2.o inputs/many3.o" > inputs/many.args
readelf -hW inputs/many0.o | grep 'Number of section' > inputs/many.txt
ls -la inputs/*.o >> inputs/many.txt
echo done > inputs/done
