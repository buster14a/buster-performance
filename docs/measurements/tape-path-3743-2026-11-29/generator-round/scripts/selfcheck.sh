#!/bin/bash
# selfcheck.sh TREE: the repository's own checks that read the tape path's source with buster's front end, and the
# tape path's test, from a built tree. Run under the lock.
cd "$1" || exit 1
git log --oneline -1
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
"$clang" -dM -E -march=native -fwrapv -funsigned-char -x c /dev/null > build/predefines.h
./build/compiler parse -fsyntax-only -march=native -Isrc -fwrapv -funsigned-char --predefines build/predefines.h src/buster/compiler/main.c > /dev/null 2> build/selfparse.err; echo "parse: status $? $(head -c 300 build/selfparse.err)"
./build/compiler -fsyntax-only -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror src/buster/compiler/main.c > /dev/null 2> build/selfcheck.err; echo "check: status $? $(head -c 600 build/selfcheck.err)"
./build/compiler test-call-graph 2>&1 | tail -1
./build.sh check-call-graph --config Release 2>&1 | tail -2
./build/compiler test-tape 2>&1 | tail -1
