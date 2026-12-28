// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <stdio.h>
extern int nested(int n, int rounds);
extern int do_if(int n, int rounds);
extern int forward(int n, int skip);
extern int indirect(int n, int rounds);
extern int direct(int n, int rounds);
extern int sibling(int n, int flag);
extern int whole(int n);
extern int element(int n);
extern int address(int n);
extern int retry(int n);

int main(void)
{
    const int n = 8192;
    const int rounds = 2048;
    const int a = nested(n, rounds);
    const int b = do_if(n, rounds);
    const int c = forward(n, 0);
    const int d = forward(n, 1);
    const int e = indirect(n, rounds);
    const int f = direct(n, rounds);
    const int g = sibling(n, 3);
    const int h = whole(n);
    const int i = element(n);
    const int j = address(n);
    const int k = retry(4);
    printf("%d %d %d %d %d %d %d %d %d %d %d\n", a, b, c, d, e, f, g, h, i, j, k);
    return a != 18432 || b != 7168 || c != 23 || d != 14 || e != 7168 || f != 7168 || g != 13 || h != 8193 || i != 3 || j != 3 || k != 34;
}
