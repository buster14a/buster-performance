// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Internal loads in tq_deep_levels, with and without __typeof__.
int named(volatile int ***b)
{
    __typeof__(&b) e = &b;
    return ****e;
}

int spelled(volatile int ***b)
{
    volatile int ****e = &b;
    return ****e;
}
