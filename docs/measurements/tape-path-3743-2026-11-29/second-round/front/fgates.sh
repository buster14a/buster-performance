#!/bin/bash
# fgates.sh: the front's gates on the working tree (/home/user/buster): token-exact against clang on sqlite3.c,
# shell.c, the c-testsuite and tests/preprocessor/cases; the skip and define fuzzers; test-tape; the vector-target
# compile and the static analyzer. One line a gate.
cd /home/user/work/front
B=/home/user/buster
./build.sh -w 2>&1 | grep -E "error" | head -5
./sqcheck.sh --quiet > /tmp/claude-0/sq.out 2>&1; echo "sqlite3.c: oracle status $? (0 is the same tokens) $(tail -1 /tmp/claude-0/sq.out | cut -c1-100)"
SRC=shell.c ./sqcheck.sh --quiet > /tmp/claude-0/sh.out 2>&1; echo "shell.c: oracle status $? $(tail -1 /tmp/claude-0/sh.out | cut -c1-100)"
./suite.sh c-testsuite /home/user/work/c-testsuite/tests/single-exec/*.c 2>&1 | tail -1
./suite.sh cases $B/tests/preprocessor/cases/*.c 2>&1 | tail -1
for seed in 11 12; do python3 skipfuzz.py $seed 300 2>&1 | tail -1; done
COND=1 TAG=a python3 skipfuzz.py 13 300 2>&1 | tail -1
python3 deffuzz.py 21 300 2>&1 | tail -1
echo "plans (each 0): $(for f in plans/*.c; do python3 oracle.py check --quiet -- $f > /dev/null 2>&1; echo -n "$? "; done)"
for seed in 41 42; do python3 planfuzz.py $seed 200 > /tmp/claude-0/pf.out 2>&1; echo "planfuzz: $(grep -c FAIL /tmp/claude-0/pf.out) FAIL, $(tail -n 1 /tmp/claude-0/pf.out)"; done
VF="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni"
cd /home/user/work/int && clang -O1 -g $VF -I$B/src -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror tt_main.c $B/src/buster/compiler/c_tape.c -o tt 2>&1 | grep -E "error|warning" -A3 | head -8; ./tt | tail -1
cd $B && echo "analyzer: $(clang $VF -O3 -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror --analyze -Xanalyzer -analyzer-output=text -Xclang -analyzer-werror -ferror-limit=0 -fno-color-diagnostics src/buster/compiler/c_tape.c -o /dev/null 2>&1 | grep -cE '(error|warning): ') findings"
