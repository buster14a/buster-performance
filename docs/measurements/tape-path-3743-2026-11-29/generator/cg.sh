#!/bin/bash
# cg.sh [N]: the generator's instructions on sqlite3's stream by callgrind (a build without AVX-512 for valgrind):
# the total under tape_cc_declaration, then the N functions with the most of their own.
cd "$(dirname "$0")"
n=${1:-14}
clang -O3 -g -march=haswell -I/home/user/wt-gen/src -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function gen_main_cg.c -o gen-cg 2>&1 | grep error
valgrind --tool=callgrind --callgrind-out-file=cg.out ./gen-cg sq-bench/sqlite3.i -o /dev/null > /dev/null 2>&1
callgrind_annotate --inclusive=yes cg.out 2>&1 | grep -E "c_tape_cc.c:tape_cc_declaration \[" | head -1 | awk '{print "generator instructions:", $1}'
callgrind_annotate cg.out 2>&1 | grep -E "^ *[0-9,]+ \(" | grep -v "scalar_front\|libc\|ld-linux\|intern\|PROGRAM" | head -$n | sed 's|/home/user/wt-gen/src/buster/compiler/||; s| \[/home/user/work/gen/gen-cg\]||' | cut -c1-90
