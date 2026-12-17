#!/usr/bin/env bash
# Run after widths.sh. Compare a pointer difference without reading the array.
set -euo pipefail
source <(sed '/^for variant in stock probe/,$d' run.sh)
export EXCLUSIVE_TITLE="Wavefront one-past pointer subtraction test"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5309
cd widths
cat >delta.c <<'END_C'
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#define _GNU_SOURCE
#include <stdio.h>
#include <sys/mman.h>

extern long pointer_delta(const int* p);

int main(void)
{
    const size_t count = 536870912u;
    const size_t bytes = count * sizeof(int);
    void* const region = mmap(NULL, bytes, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    int status = 2;
    if (region != MAP_FAILED)
    {
        const long observed = pointer_delta(region);
        printf("observed %ld expected %zu\n", observed, count);
        status = observed == (long)count ? 0 : 1;
        if (munmap(region, bytes) != 0)
        {
            status = 2;
        }
    }
    return status;
}
END_C
for mode in stock clang; do
    echo "=== $mode ==="
    run_locked "$clang" -std=c17 -O0 -Wall -Wextra -Werror delta.c "$mode.o" -o "delta-$mode"
    rc=0
    run_locked "./delta-$mode" || rc=$?
    echo "driver test status $rc"
    if (( rc > 1 )); then exit "$rc"; fi
done
