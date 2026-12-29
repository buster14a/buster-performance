// SysV AMD64 LP64 ABI fixture (#6739). Compile with -std=c17 -DBUSTER_CASE=N
// (N=1..6), once with -DBUSTER_CALLER for main and once without it for the
// callees, then link the two objects. Case 6 alone uses <stdarg.h>.

#if BUSTER_CASE == 6
#include <stdarg.h>
#endif

#include "abi.h"

#ifdef BUSTER_CALLER

int main(void)
{
    int status = 1;
#if BUSTER_CASE == 1
    const long integers = abi_ints(3, -5, 7, -11, 13, -17, 19, -23);
    const double doubles = abi_doubles(0.5, -1.25, 2.0, -2.75, 3.5, -4.25, 5.0, -5.75, 6.5, -7.25);
    if (integers == -118 && doubles == -40.0)
    {
        status = 0;
    }
#elif BUSTER_CASE == 2
    const AbiMix in = {
        7,
        -3,
        3.25,
    };
    const AbiMix out = abi_mix(5, in, 2.5, 11);
    if (out.i == 23 && out.j == -1 && out.d == 19.125)
    {
        status = 0;
    }
#elif BUSTER_CASE == 3
    const AbiBig in = {
        10,
        20,
        30,
    };
    const AbiBig out = abi_big(3, in, 4);
    if (out.a == 17 && out.b == 43 && out.c == 26)
    {
        status = 0;
    }
#elif BUSTER_CASE == 4
    const signed char sc = -7;
    const unsigned char uc = 250;
    const short ss = -30000;
    const unsigned short us = 60000;
    const int args = abi_subword_args(sc, uc, ss, us, 12);
    const int rsc = abi_ret_sc(-100);
    const int ruc = abi_ret_uc(200);
    const int rss = abi_ret_ss(-20000);
    const int rus = abi_ret_us(50000);
    if (args == 270755 && rsc == -100 && ruc == 200 && rss == -20000 && rus == 50000)
    {
        status = 0;
    }
#elif BUSTER_CASE == 5
    int a[3] = {
        1,
        2,
        3,
    };
    int m[3][3] = {
        {
            4,
            5,
            6,
        },
        {
            7,
            8,
            9,
        },
        {
            10,
            11,
            12,
        },
    };
    int p[3] = {
        13,
        14,
        15,
    };
    const int q[3] = {
        16,
        17,
        18,
    };
    const long sum = abi_decay(a, 3, m, p, q);
    if (sum == 390 && a[0] == 101 && a[2] == 3 && p[0] == 213 && p[2] == 15 && q[0] == 16)
    {
        status = 0;
    }
#elif BUSTER_CASE == 6
    const long got = abi_var(6, 3, 0.5, -4, 1.25, 5, -2.5);
    if (got == -20)
    {
        status = 0;
    }
#endif
    return status;
}

#else

#if BUSTER_CASE == 1
long abi_ints(long a0, long a1, long a2, long a3, long a4, long a5, long a6, long a7)
{
    return a0 + a1 * 2 + a2 * 3 + a3 * 4 + a4 * 5 + a5 * 6 + a6 * 7 + a7 * 8;
}

double abi_doubles(double d0, double d1, double d2, double d3, double d4,
                   double d5, double d6, double d7, double d8, double d9)
{
    return d0 + d1 * 2.0 + d2 * 3.0 + d3 * 4.0 + d4 * 5.0 +
           d5 * 6.0 + d6 * 7.0 + d7 * 8.0 + d8 * 9.0 + d9 * 10.0;
}
#elif BUSTER_CASE == 2
AbiMix abi_mix(int tag, AbiMix m, double scale, int tail)
{
    AbiMix result;
    result.i = tag + m.i + tail;
    result.j = m.j * 2 + tag;
    result.d = m.d * scale + (double)tail;
    return result;
}
#elif BUSTER_CASE == 3
AbiBig abi_big(long tag, AbiBig x, long tail)
{
    AbiBig result;
    result.a = x.a + tag + tail;
    result.b = x.b * 2 + tag;
    result.c = x.c - tail;
    return result;
}
#elif BUSTER_CASE == 4
int abi_subword_args(signed char sc, unsigned char uc, short ss, unsigned short us, int base)
{
    return (int)sc + (int)uc * 3 + (int)ss * 5 + (int)us * 7 + base;
}

signed char abi_ret_sc(int x)
{
    return (signed char)x;
}

unsigned char abi_ret_uc(int x)
{
    return (unsigned char)x;
}

short abi_ret_ss(int x)
{
    return (short)x;
}

unsigned short abi_ret_us(int x)
{
    return (unsigned short)x;
}
#elif BUSTER_CASE == 5
long abi_decay(int a[], int n, int m[][3], int* p, const int* q)
{
    long total = 0;
    for (int i = 0; i < n; i += 1)
    {
        total += (long)a[i] + (long)m[i][2] * 2 + (long)p[i] * 3 + (long)q[i] * 4;
    }
    a[0] += 100;
    *p += 200;
    return total;
}
#elif BUSTER_CASE == 6
long abi_var(int n, ...)
{
    va_list ap;
    va_start(ap, n);
    long total = 0;
    for (int i = 0; i < n; i += 1)
    {
        if ((i & 1) == 0)
        {
            const int value = va_arg(ap, int);
            total += (long)value * (i + 1);
        }
        else
        {
            const double value = va_arg(ap, double);
            total += (long)(value * (double)(i + 1) * 4.0);
        }
    }
    va_end(ap);
    return total;
}
#endif

#endif
