// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
int b[6];
static inline int after(void)
{
    return sizeof(a) + sizeof(b);
}
