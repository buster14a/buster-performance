#!/usr/bin/env bash
# main-batch-bugs.sh DIR CC...: three mistakes of main's batches at 57eacc582b, in a new directory DIR. CC is a buster-cc; clang's answer comes last.
set -u
D=$1; shift; mkdir "$D" && cd "$D" || exit 1
# A header defines M, includes one that changes it for the second file alone, and tests it: main keeps the first file's branch.
printf '#ifdef A\n#undef M\n#define M 2\n#endif\n' > b.h
printf '#define M 1\n#include "b.h"\n#if M == 1\nstatic int v(void) { return 1; }\n#else\nstatic int v(void) { return 2; }\n#endif\n#undef M\n' > a.h
printf '#include "a.h"\nint u1(void) { return v(); }\n' > u1.c
printf '#define A 1\n#include "a.h"\nint u2(void) { return v(); }\n' > u2.c
printf 'int u1(void); int u2(void); int printf(const char*, ...); int main(void) { printf("%%d %%d\\n", u1(), u2()); return 0; }\n' > m.c
# The padding before an aligned string has bytes of the source text.
printf 'const char* w(void) { return "x"; } const int* r(void) { return L"yz"; }\n' > p.c
# More than 131,072 names in the files of one batch together.
for f in 0 1 2; do awk -v f=$f 'BEGIN { for (i = 0; i < 50000; i++) printf "extern int e%d_%d;\n", f, i; printf "int n%d(void) { return e%d_7; }\n", f, f }' > n$f.c; done
for c in "$@"; do
  echo "== $c"; "$c" -w -c u1.c u2.c m.c && cc u1.o u2.o m.o -o m && ./m
  "$c" -w -c n0.c n1.c n2.c; echo "three files with 50,000 names each: exit $?"
  "$c" -w -c p.c && objdump -s -j .rodata p.o | tail -1
done
echo "== clang"; clang -w -c u1.c u2.c m.c && clang u1.o u2.o m.o -o m && ./m
