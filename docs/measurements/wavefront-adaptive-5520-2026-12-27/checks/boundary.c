// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// No headers. The builtin name ends the first 64-token capture group.
static __attribute__((always_inline)) inline int plus(int x)
{
    return x + 1;
}

int small(int x)
{
    return plus(x);
}

int loop(int x)
{
    int n = 0;
    while (x-- > 0)
    {
        n++;
    }
    return n;
}

int jump(int x)
{
again:
    if (x > 0)
    {
        x--;
        goto again;
    }
    return x;
}

int forever(int x)
{
    for (;;)
    {
        return x;
    }
}

#define BUSTER_TEN ; ; ; ; ; ; ; ; ; ;
int edge(int x)
{
    BUSTER_TEN BUSTER_TEN BUSTER_TEN BUSTER_TEN BUSTER_TEN BUSTER_TEN ;
    return __builtin_constant_p(x);
}

int main(void)
{
    return small(3) != 4 || loop(9) != 9 || jump(4) || forever(9) != 9 || edge(9);
}
