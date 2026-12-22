#!/bin/bash
# inputs.sh: the synthetic program of gen.py as PIC -O2 (pie_o), PIC -O2 -g (pie_g) and position-dependent (abs_o) objects, and hello.
cd $HOME/buster-fast-bench/5845-claude/inputs || exit 2
mkdir -p src pie_o pie_g abs_o hello; (cd src && python3 ../../scripts/gen.py)
printf '#include <stdio.h>\nint main(void){puts("hello");return 0;}\n' > hello/hello.c; clang -O2 -fPIE -c hello/hello.c -o hello/hello.o
compile() { ls src/*.c | xargs -P8 -n16 sh -c 'd=$0; for f; do b=$(basename $f .c); case $d in pie_o) o="-fPIE";; pie_g) o="-fPIE -g";; abs_o) o="-fno-pie";; esac; clang -O2 $o -c $f -o $d/$b.o || exit 255; done' $1; }
compile pie_o; compile pie_g; compile abs_o; du -sh pie_o pie_g abs_o
