#!/bin/bash
# harness.sh REPO: the checker tests' harness (check_test_program_harness, c_check_program_test.c: clang's build of the
# functions the programs call and of the calls into theirs, with the main that runs tested() and oracle_tested() on
# the same inputs) written to harness.c here and compiled for both signednesses of plain char, with the tests' flags.
# The text is cut from the repository's file: from the transparent unions' macros to the end of the string.
S=$1/src/buster/compiler; cd "$(dirname "$0")"
first=$(grep -n '^#define BUSTER_CHECK_TEST_TRANSPARENT_UNIONS' $S/c_check_program_test.c | cut -d: -f1)
start=$(grep -n '^static const char check_test_program_harness\[\] =' $S/c_check_program_test.c | cut -d: -f1)
last=$(awk -v s=$start 'NR > s && /";$/ { print NR; exit }' $S/c_check_program_test.c)
{ echo '#include <stdio.h>'; echo '#include <stdbool.h>'; echo '#include <stdint.h>'; sed -n "${first},${last}p" $S/c_check_program_test.c
  echo 'int main(void){ fwrite(check_test_program_harness, 1, sizeof(check_test_program_harness) - 1, stdout); return 0; }'; } > emit.c
clang -w -I$S emit.c -o emit && ./emit > harness.c || exit 1
for s in signed unsigned; do clang -std=gnu17 -O0 -march=x86-64 -ffp-contract=off -fno-common -f$s-char -Wno-unused-value -no-pie -w -c harness.c -o harness-$s.o || exit 1; done
ls -la harness-signed.o harness-unsigned.o
