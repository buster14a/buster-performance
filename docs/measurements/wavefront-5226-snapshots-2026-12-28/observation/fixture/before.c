// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
extern int a[], b[];
static inline int before(void)
{
    return a[1] + b[1];
}
