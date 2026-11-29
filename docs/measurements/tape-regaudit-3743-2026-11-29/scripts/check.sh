#!/bin/bash
# check.sh: tree/ built for Release and the repository's checks that read the tape path's sources, test-tape, and
# the ptrdiff case through the product's own -c --tape. Run under the lock.
W=$(cd "$(dirname "$0")" && pwd)
cd "$W/tree" || exit 1
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
echo "load before: $(cat /proc/loadavg)"
./build.sh --config Release 2>&1 | tail -3
"$clang" -dM -E -march=native -fwrapv -funsigned-char -x c /dev/null > build/predefines.h
./build/compiler parse -fsyntax-only -march=native -Isrc -fwrapv -funsigned-char --predefines build/predefines.h src/buster/compiler/main.c > /dev/null 2> build/selfparse.err; echo "parse: status $? $(head -c 300 build/selfparse.err)"
./build/compiler -fsyntax-only -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror src/buster/compiler/main.c > /dev/null 2> build/selfcheck.err; echo "check: status $? $(head -c 600 build/selfcheck.err)"
./build/compiler test-call-graph 2>&1 | tail -1
./build.sh check-call-graph --config Release 2>&1 | tail -2
./build/compiler test-tape 2>&1 | tail -2
cd "$W/cases" && "$W/tree/build/compiler" -c --tape ptrdiff.c -o ptrdiff.product.o && readelf -p .comment ptrdiff.product.o | grep -o "buster tape" && "$clang" ptrdiff.product.o ptrdiff_main.o -o ptrdiff.product.exe && echo "product: $(./ptrdiff.product.exe | tr '\n' ' ')" && echo "clang:   $(./ptrdiff.clang.exe | tr '\n' ' ')"
echo "load after: $(cat /proc/loadavg)"
