// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

// GNU17 macro substitution, measured as the returned integer.
#if BUSTER_CASE < 7
#define SINK(a,b) b
#define FORWARD(a,b) SINK(a,b)
#define AGAIN(a,b) FORWARD(a,b)
#define EXPAND(x) x
#define EMPTY(...)
#define REPLACE(x) EMPTY(x)
#define LOAD() __COUNTER__
#define VALUEA() __COUNTER__
#define VALUEB() __COUNTER__
int main(void)
{
#if BUSTER_CASE == 1
    int t = SINK(__COUNTER__,9);
#elif BUSTER_CASE == 2
    int t = FORWARD(__COUNTER__,9);
#elif BUSTER_CASE == 3
    int t = AGAIN(__COUNTER__,9);
#elif BUSTER_CASE == 4
    int t = FORWARD(LOAD(),9);
#elif BUSTER_CASE == 5
    int t = FORWARD(EXPAND(__COUNTER__),9);
#elif BUSTER_CASE == 6
    int t = REPLACE(__COUNTER__) 9;
#endif
    return (t != 9) * 10 + __COUNTER__;
}
#elif BUSTER_CASE < 16
#define typeof 7
#define __complex__ 8
#define __real__ 9
#define __imag__ 10
#define TYPE typeof
#define FTYPE() typeof
#define ARGT(x) (typeof + (x))
#define WTYPE TYPE
#define COMPLEX __complex__
#define REAL __real__
#define IMAG __imag__
#define EXPAND(x) x
int main(void)
{
#if BUSTER_CASE == 7
    return typeof;
#elif BUSTER_CASE == 8
    return TYPE;
#elif BUSTER_CASE == 9
    return FTYPE();
#elif BUSTER_CASE == 10
    return ARGT(1);
#elif BUSTER_CASE == 11
    return WTYPE;
#elif BUSTER_CASE == 12
    return COMPLEX;
#elif BUSTER_CASE == 13
    return REAL;
#elif BUSTER_CASE == 14
    return IMAG;
#elif BUSTER_CASE == 15
    return EXPAND(typeof);
#endif
}
#else
#error "define BUSTER_CASE=1..15"
#endif
