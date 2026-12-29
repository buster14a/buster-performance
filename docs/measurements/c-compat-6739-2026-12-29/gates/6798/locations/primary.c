// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
extern int printf(const char *, ...);
#define DUP(a) a, a
#define TWO(a) DUP(a)
#define STRING_I(a) #a
#define STRING(a) STRING_I(a)
#define SHOW(where) do { \
    printf("%s\t%d\t%s\t%s\t%s\t%s\t%s\t%s\n", (where), \
        __INCLUDE_LEVEL__, __FILE__, __FILE_NAME__, __BASE_FILE__, \
        TWO(__TIMESTAMP__), STRING(__TIMESTAMP__)); \
} while (0)
int main(void)
{
    SHOW("unit");
#include "outer.h"
    SHOW("back");
#line 100 "synthetic/other.c"
    SHOW("mapped");
#include "outer.h"
    SHOW("end");
    return 0;
}
