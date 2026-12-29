// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <x86intrin.h>
_Static_assert(sizeof(__bf16) == 2, "storage");
_Static_assert(_Alignof(__bf16) == 2, "alignment");
float round_trip(float value)
{
    volatile __bf16 stored = (__bf16)value;
    return (float)stored;
}
int main(void)
{
    return round_trip(1.5f) != 1.5f;
}
