#!/bin/bash
# smoke.sh: AGENTS.md's smoke commands that touch the front, on the last tree.
cd /home/user/buster
echo "== self-check"; ./build/compiler -fsyntax-only -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror src/buster/compiler/main.c; echo "status $?"
echo "== parse"; ./build/compiler parse -fsyntax-only -march=native -Isrc -fwrapv -funsigned-char --predefines build/predefines.h src/buster/compiler/main.c > /dev/null; echo "status $?"
echo "== test-files"; ./build/compiler test-files 2>&1 | tail -1
echo "== test-files (units)"; ./build/compiler test-files -march=native -Isrc -fwrapv -funsigned-char --predefines build/predefines.h src/buster/compiler/main.c src/buster/compiler/*_benchmark.c 2>&1 | tail -1
echo "== c-testsuite"; ./build/compiler test-c-testsuite --cross-check --subset tests/c-testsuite/subset.txt build/c-testsuite 2>&1 | tail -1
echo "== test-preprocessor"; ./build/compiler test-preprocessor --clang 2>&1 | tail -1
echo "== test-lexer"; ./build/compiler test-lexer 2>&1 | tail -1
echo "== test-tier0"; ./build/compiler test-tier0 --cross-check 2>&1 | tail -1
echo "== test-executable"; ./build/compiler test-executable 2>&1 | tail -1
echo "== test-link"; ./build/compiler test-link 2>&1 | tail -1
