#!/bin/bash
# gates.sh: every gate of the generator on the worktree's sources: the integration's test-tape, the vector target's
# compile, the own programs, the c-testsuite, sqlite's scripts in both configurations, tiny windows, the call graph.
cd "$(dirname "$0")"
S=/home/user/wt-gen/src
fail=0
(cd /home/user/work/int && clang -O1 -g -march=native -I$S -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror tt_main.c $S/buster/compiler/c_tape.c -o tt-gen 2>&1 | head -5 && ./tt-gen 2>&1 | tail -1) || fail=1
clang -O1 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -I$S -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror -c $S/buster/compiler/c_tape.c -o /dev/null && echo "vector target: compiles" || fail=1
./build.sh release 2>&1 | grep -E "error|warning" && fail=1
./ttest.sh ./gen-release 2>&1 | tr '\n' ' '; echo
./ctest.sh ./gen-release 2>&1 | head -1
./sqtest.sh bench ./gen-release 2>&1 | tail -4 | tr '\n' ' '; echo
./sqtest.sh shell ./gen-release 2>&1 | tail -4 | tr '\n' ' '; echo
for w in 1 7 100; do ./gen-release sq-bench/sqlite3.i -o /tmp/claude-0/gw$w.o --window $w --quiet > /dev/null 2>&1; cmp -s sq-bench/sqlite3-tape.o /tmp/claude-0/gw$w.o && echo -n "window $w identical; " || { echo -n "window $w DIFFERENT; "; fail=1; }; done; echo
clang -O3 -Xclang -disable-llvm-passes -S -emit-llvm -march=native -I$S -fwrapv -funsigned-char -fno-strict-aliasing -w gen_main.c -o /tmp/claude-0/gen.ll && python3 callgraph.py /tmp/claude-0/gen.ll
(cd fuzz && rm -rf out && ./run.sh 1 60 2>&1 | tail -1)
exit $fail
