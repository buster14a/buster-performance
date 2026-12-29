// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

#include <stdio.h>

unsigned long long check(void);

int main(void)
{
    printf("%llu\n", check());
    return 0;
}
