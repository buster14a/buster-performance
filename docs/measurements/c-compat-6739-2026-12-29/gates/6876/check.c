/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
int lb_math_args(float, long, long double);
int main(void)
{
    return lb_math_args(1.0f, 3L, 0x1.000000000000001p0L) != 15;
}
