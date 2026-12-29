// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
static int test(int n)
{
    int data[16] = {0};
    int k = 0;
#if BUSTER_CASE == 1
    auto p = (int (*)[++k + n])data;
#elif BUSTER_CASE == 2
    auto p = (const int (*)[++k + n])data;
#elif BUSTER_CASE == 3
    auto p = (volatile int (*)[++k + n])data;
#elif BUSTER_CASE == 4
    auto p = (const volatile int (*)[++k + n])data;
#elif BUSTER_CASE == 5
    const auto p = (int (*)[++k + n])data;
#elif BUSTER_CASE == 6
    _Atomic auto p = (int (*)[++k + n])data;
#elif BUSTER_CASE == 7
    typedef int value;
    auto p = (const value (*)[++k + n])data;
#elif BUSTER_CASE == 8
    auto p = (int (*)[++k + n][2])data;
#else
#error "define BUSTER_CASE from 1 to 8"
#endif
    if (k != 1) return 1;
    unsigned long bytes = sizeof *p;
    if (k != 1) return 2;
    return bytes != (unsigned long)(n + 1) * sizeof(int) * (BUSTER_CASE == 8 ? 2 : 1);
}
int main(void) { volatile int n = 3; return test(n); }
