// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// ISO C17 sequencing probes selected with -DBUSTER_CASE=1..16.
// Each case returns 0 only when the sequenced behavior holds.

#if BUSTER_CASE == 1
int main(void)
{
    volatile int flag = 1;
    volatile int state = 0;
    _Static_assert(_Generic((1 || 0), int: 1, default: 0), "|| result is int");
    return (flag || ++state) != 1 || state != 0;
}
#elif BUSTER_CASE == 2
int main(void)
{
    volatile int flag = 0;
    volatile int state = 0;
    int r = flag || (state = 9);
    _Static_assert(_Generic((0 || 1), int: 1, default: 0), "|| result is int");
    return r != 1 || state != 9;
}
#elif BUSTER_CASE == 3
int main(void)
{
    volatile int flag = 0;
    volatile int state = 0;
    _Static_assert(_Generic((0 && 1), int: 1, default: 0), "&& result is int");
    return (flag && ++state) != 0 || state != 0;
}
#elif BUSTER_CASE == 4
int main(void)
{
    volatile int flag = 1;
    volatile int state = 0;
    int r = flag && (state = 8);
    _Static_assert(_Generic((1 && 2), int: 1, default: 0), "&& result is int");
    return r != 1 || state != 8;
}
#elif BUSTER_CASE == 5
int main(void)
{
    volatile int left = 0;
    volatile int right = 0;
    int v = (left == 0) ? (left = 5) : (right = 7);
    _Static_assert(_Generic((1 ? 1 : 2), int: 1, default: 0), "?: result is int");
    return v != 5 || left != 5 || right != 0;
}
#elif BUSTER_CASE == 6
int main(void)
{
    volatile int left = 0;
    volatile int right = 0;
    int v = (left != 0) ? (left = 5) : (right = 7);
    _Static_assert(_Generic((0 ? 1 : 2), int: 1, default: 0), "?: result is int");
    return v != 7 || left != 0 || right != 7;
}
#elif BUSTER_CASE == 7
int main(void)
{
    volatile int a = 0;
    volatile int b = 0;
    int v = (a == 0) ? ++a, a + 4 : ++b;
    return v != 5 || a != 1 || b != 0;
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile int a = 0;
    volatile int b = 0;
    int v = (a != 0) ? ++a, a + 4 : (++b, b + 6);
    return v != 7 || a != 0 || b != 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile int state = 0;
    int v = (state = 1, state += 2, state * 2);
    return v != 6 || state != 3;
}
#elif BUSTER_CASE == 10
int main(void)
{
    volatile int count = 0;
    int v = (++count, ++count, 9);
    return v != 9 || count != 2;
}
#elif BUSTER_CASE == 11
int main(void)
{
    volatile int state = 0;
    state = 1;
    state += 2;
    return state != 3;
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile int state = 0;
    if (state++ == 0) {
        state += 2;
    }
    return state != 3;
}
#elif BUSTER_CASE == 13
int main(void)
{
    volatile int sum = 0;
    int i;
    for (i = 0, sum = 0; i < 4; i++, sum += i)
    {
    }
    return i != 4 || sum != 10;
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile int sum = 0;
    for (int i = 1; i <= 3; ++i) {
        sum += i;
    }
    return sum != 6;
}
#elif BUSTER_CASE == 15
static int check(int left, int right, volatile int *a, volatile int *b)
{
    return left == 0 && right == 0 && *a == 1 && *b == 1;
}
int main(void)
{
    volatile int a = 0;
    volatile int b = 0;
    return !check(a++, b++, &a, &b);
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile int state = 0;
    int r = !(state++);
    _Static_assert(_Generic((!0), int: 1, default: 0), "! result is int");
    _Static_assert(_Generic((0 < 1), int: 1, default: 0), "< result is int");
    return r != 1 || state != 1;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
