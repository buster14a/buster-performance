// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <stdarg.h>
#include <stdio.h>
typedef long (*Old)();
typedef long (*Fixed)(double,int);
typedef long (*Var)(int,...);
long old_direct(float,short);
long old_int(signed char);
long old_indirect(Old,float,short);
long fixed_direct(float,short);
long fixed_indirect(Fixed,float,short);
long var_direct(float,short);
long var_indirect(Var,float,short);

long fixed(double a, int b) { return (long)(4*a) + 10*b; }
long unprototyped(double a, int b) { return fixed(a,b); }
long integer_only(int a) { return a; }
long variadic(int sentinel, ...)
{
    va_list ap;
    va_start(ap,sentinel);
    double a = va_arg(ap,double);
    int b = va_arg(ap,int);
    va_end(ap);
    return sentinel == 42 ? fixed(a,b) : -1;
}

int main(void)
{
    Old volatile old = fixed;
    Fixed volatile fp = fixed;
    Var volatile vp = variadic;
    long got[] = {
        old_direct(3.25f,-9), old_indirect(old,3.25f,-9), fixed_direct(3.25f,-9),
        fixed_indirect(fp,3.25f,-9), var_direct(3.25f,-9), var_indirect(vp,3.25f,-9), old_int(-7)
    };
    int bad = 0;
    for (unsigned i = 0; i != 7; ++i)
    {
        printf("%ld%c",got[i],i == 6 ? '\n' : ' ');
        bad |= got[i] != (i == 6 ? -7 : -77);
    }
    return bad;
}
