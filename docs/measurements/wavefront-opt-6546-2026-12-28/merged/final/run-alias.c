// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compile separately with GCC and Clang. alias.h has the declarations from alias.c.
#include "alias.h"
#include <stdio.h>

I glob;
I *gptr = &glob;
I *get(void) { return gptr; }
struct S box;
int *plain;
I *twin;
I2 *twin2;
int c;
I *volatile ptr;
_Atomic(P) ap;
_Atomic I atomic_source;
I array[5];
A aa;
static unsigned called;

static int invoke(int *p)
{
    ++called;
    return *p == 0 ? glob : -1;
}

static int test(int n)
{
    I values[4] = { 11, n, 33, 44 };
    int ordinary = n;
    P q = &ordinary;
    PA pointers = { q, 0, 0, 0 };
    IA group = { n, 22, 33, 44 };
    glob = n;
    box = (struct S){ n, &glob, n, n, q };
    atomic_source = n;
    ap = q;
    array[3] = n;
    aa[1] = n;
    #define VERIFY(name, arg) do { if (name(arg) != n) { fprintf(stderr, #name " failed for %d\n", n); return 1; } } while (0)
    #include "calls.inc"
    #undef VERIFY
    return 0;
}

int main(void)
{
    for (int n = 1; n <= 4096; ++n)
    {
        if (test(n)) return 1;
    }
    if (called != 4096) return 2;
    printf("PASS 87 functions x 4096 cases, %u callbacks\n", called);
    return 0;
}
