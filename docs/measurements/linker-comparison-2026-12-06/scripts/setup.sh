#!/bin/bash
# One hold: builds the harness, compiles hello.o, records the clang driver's link lines and each linker's options.
D=$HOME/buster-fast-bench/linkers-claude
cd $D
mkdir -p results/setup
{
set -x
clang -O2 -Wall -o bin/linkbench inputs/linkbench.c
clang -O2 -c inputs/hello/hello.c -o inputs/hello/hello.o
cd inputs/hello
clang -### hello.o -o hello 2> $D/results/setup/clang-pie.txt
clang -### -static hello.o -o hello 2> $D/results/setup/clang-static.txt
clang -### -static-pie hello.o -o hello 2> $D/results/setup/clang-static-pie.txt
clang -### -no-pie -static hello.o -o hello 2> $D/results/setup/clang-no-pie-static.txt
clang++ -### hello.o -o hello 2> $D/results/setup/clangxx-pie.txt
cd $D
for l in ld.bfd ld.gold ld.lld mold wild; do $l --version > results/setup/version-$l.txt 2>&1; $l --help > results/setup/help-$l.txt 2>&1; done
bin/bald --version > results/setup/version-bald.txt 2>&1; bin/bald --help-all > results/setup/help-bald.txt 2>&1
bin/radlink /help > results/setup/help-radlink.txt 2>&1
lld-link --version > results/setup/version-lld-link.txt 2>&1
tree/build/compiler link-foreign --help > results/setup/help-link-foreign.txt 2>&1
uname -a > results/setup/uname.txt; cat /proc/cpuinfo | grep "model name" | head -1 >> results/setup/uname.txt
ldd --version | head -1 >> results/setup/uname.txt
findmnt -no FSTYPE,OPTIONS /dev/shm >> results/setup/uname.txt
} > results/setup/setup.log 2>&1
echo finished > results/setup/done
