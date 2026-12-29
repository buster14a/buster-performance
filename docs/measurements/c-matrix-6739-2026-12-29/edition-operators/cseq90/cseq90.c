/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/* ISO C90 expression sequencing controls; select with -DBUSTER_CASE=1..16. */

#if BUSTER_CASE == 1
int main(void)
{
    volatile int r = 0;
    return (r = 3, r + 4) != 7 || r != 3;
}
#elif BUSTER_CASE == 2
int main(void)
{
    volatile int r = 0;
    volatile int v;
    v = (r = 1, r += 2, r * 4);
    return r != 3 || v != 12;
}
#elif BUSTER_CASE == 3
int main(void)
{
    volatile int r = 0;
    volatile int v;
    v = (r = 2) == 2 ? r + 3 : (r = 9);
    return v != 5 || r != 2;
}
#elif BUSTER_CASE == 4
int main(void)
{
    volatile int r = 0;
    volatile int v;
    v = (r = 1) == 0 ? (r = 7) : r + 4;
    return v != 5 || r != 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    volatile int r = 0;
    volatile int v;
    v = r && (r = 5);
    return v != 0 || r != 0;
}
#elif BUSTER_CASE == 6
int main(void)
{
    volatile int r = 0;
    volatile int v;
    v = (r = 1) && (r += 2);
    return v != 1 || r != 3;
}
#elif BUSTER_CASE == 7
int main(void)
{
    volatile int r = 0;
    volatile int v;
    v = (r = 1) || (r = 5);
    return v != 1 || r != 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile int r = 5;
    volatile int v;
    v = (r = 0) || (r += 3);
    return v != 1 || r != 3;
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile int i = 0;
    volatile int v;
    v = i++;
    return v != 0 || i != 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    volatile int r = 0;
    if ((r = 1) == 2)
    {
        return 1;
    }
    return r != 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    volatile int n = 0;
    do
    {
        n += 2;
    } while (++n < 0);
    return n != 3;
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile int i = 0;
    do
    {
        ++i;
    } while (i < 3);
    return i != 3;
}
#elif BUSTER_CASE == 13
int main(void)
{
    volatile int i, sum = 0;
    for (i = 0; i < 4; ++i)
    {
        sum += i;
    }
    return i != 4 || sum != 6;
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile int i, j, sum = 0;
    for (i = 0, j = 3; i < j; ++i, --j)
    {
        sum += i + j;
    }
    return i != 2 || j != 1 || sum != 6;
}
#elif BUSTER_CASE == 15
static int both(volatile int *a, volatile int *b)
{
    return *a == 1 && *b == 1;
}
int main(void)
{
    volatile int a = 0, b = 0;
    return !both((++a, &a), (++b, &b));
}
#elif BUSTER_CASE == 16
static int bump(volatile int *p)
{
    return ++(*p);
}
int main(void)
{
    volatile int n = 0, r;
    r = bump(&n);
    return r != 1 || n != 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
