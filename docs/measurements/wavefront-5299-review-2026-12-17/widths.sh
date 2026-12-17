#!/usr/bin/env bash
# Static checks only. The functions that take a pointer expect a sufficiently large array.
set -euo pipefail
source <(sed '/^for variant in stock probe/,$d' run.sh)
export EXCLUSIVE_TITLE="Wavefront constant arithmetic and index displacement check"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5309
mkdir widths
cd widths
cat >widths.c <<'END_C'
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
long long_remainder(void)
{
    return 296L % 7L;
}

unsigned long elements(void)
{
    return sizeof(int[74]) / sizeof(int);
}

const int* last_disp(const int* p)
{
    return &p[536870911];
}

const int* first_wide(const int* p)
{
    return &p[536870912];
}

const int* wrap_offset(const int* p)
{
    return &p[1073741824];
}

int read_offset(const int* p)
{
    return p[1073741824];
}

long pointer_delta(const int* p)
{
    return &p[536870912] - p;
}
END_C
for mode in stock clang; do
    driver=$root/stock-cc
    if [[ $mode == clang ]]; then driver=$clang; fi
    echo "=== $mode ==="
    run_locked "$driver" -std=c17 -O0 -c widths.c -o "$mode.o"
    run_locked objdump -dr --no-show-raw-insn "$mode.o"
done
