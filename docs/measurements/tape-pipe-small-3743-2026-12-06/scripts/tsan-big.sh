#!/bin/bash
# tsan-big.sh TSAN_COMPILER NATIVE_COMPILER DIR: a generated unit of 4,000 functions and strings behind <stdio.h>,
# <string.h> and <stdlib.h> (600 KB, 221,350 tape tokens, 14 windows), compiled piped by a ThreadSanitizer build five
# times on every CPU and three on two, each object compared with the native build's one-thread object (run in the
# cloud container, 4 CPUs, 2026-12-06, on the PR's merge with main).
set -u
tsan=$1 native=$2
mkdir -p "$3" && cd "$3"
{ echo '#include <stdio.h>'; echo '#include <string.h>'; echo '#include <stdlib.h>'; for i in $(seq 1 4000); do echo "static const char s$i[] = \"name $i\"; int f$i(int x) { int y = x * $i + (x >> 3) - (int)strlen(s$i); if (y > $i) y -= $i; return y ^ $((i % 97)); }"; done; echo 'int main(void) { int t = 0;'; for i in $(seq 1 4000 | shuf -n 50 --random-source=<(yes)); do echo "t += f$i(t);"; done; echo 'printf("%d\n", t); return 0; }'; } > big.c
"$native" -c --tape big.c -o one.o
for i in 1 2 3 4 5; do TSAN_OPTIONS=halt_on_error=0 "$tsan" -c --tape-pipe big.c -o tsan.o > tsan$i.log 2>&1; echo "run $i exit $? warnings $(grep -c 'WARNING: ThreadSanitizer' tsan$i.log) object $(cmp -s tsan.o one.o && echo same || echo DIFFERS)"; done
for i in 1 2 3; do TSAN_OPTIONS=halt_on_error=0 taskset -c 0,1 "$tsan" -c --tape-pipe big.c -o tsan.o > t2.log 2>&1; echo "CPUs 0,1 run $i exit $? warnings $(grep -c 'WARNING: ThreadSanitizer' t2.log) object $(cmp -s tsan.o one.o && echo same || echo DIFFERS)"; done
