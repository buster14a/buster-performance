// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#if BUSTER_CASE == 1
#include <stdbool.h>
int main(void)
{
    long neg = -4294967296L;
    int zero = 0;
    _Bool a = neg;
    bool b = zero;
    return !(a == 1 && b == false);
}
#elif BUSTER_CASE == 2
#include <stdbool.h>
int main(void)
{
    unsigned int ui = 0x100u;
    unsigned long long ull = 0ull;
    _Bool a = ui;
    bool b = ull;
    return !(a == 1 && b == false && (bool)(~0ull) == true);
}
#elif BUSTER_CASE == 3
#include <stdbool.h>
int main(void)
{
    volatile double dz = 0.0;
    volatile float fz = 0.0f;
    _Bool a = -dz;
    bool b = -fz;
    return !(a == 0 && b == false);
}
#elif BUSTER_CASE == 4
#include <stdbool.h>
int main(void)
{
    float f = -0.25f;
    long double ld = 0.5L;
    bool a = f;
    _Bool b = ld;
    return !(a == true && b == 1 && (bool)(-1e-300) == true);
}
#elif BUSTER_CASE == 5
#include <stdbool.h>
int main(void)
{
    int value = 0;
    int *p = &value;
    int *q = 0;
    _Bool a = p;
    bool b = q;
    return !(a == 1 && b == false);
}
#elif BUSTER_CASE == 6
static void noop(void)
{
}
int main(void)
{
    void (*fp)(void) = noop;
    _Bool a = fp;
    _Bool b = (void (*)(void))0;
    return !(a == 1 && b == 0);
}
#elif BUSTER_CASE == 7
static _Bool truth(int value)
{
    return value;
}
int main(void)
{
    return !(truth(256) == 1 && truth(0) == 0);
}
#elif BUSTER_CASE == 8
#include <stdbool.h>
int main(void)
{
    _Bool a = 0;
    bool b = false;
    a = 256;
    b = -17;
    return !(a == 1 && b == true);
}
#elif BUSTER_CASE == 9
#include <stdbool.h>
int main(void)
{
    _Bool a = 0;
    bool old = a++;
    bool now = ++a;
    return !(old == false && a == 1 && now == true);
}
#elif BUSTER_CASE == 10
#include <stdbool.h>
int main(void)
{
    struct
    {
        _Bool a : 1;
        bool b : 1;
    } s = { 0, 13 };
    return !(s.a == 0 && s.b == true);
}
#elif BUSTER_CASE == 11
#include <stdbool.h>
#if !defined(bool) || !defined(true) || !defined(false) || !defined(__bool_true_false_are_defined) || __bool_true_false_are_defined != 1
#error "stdbool.h macro contract"
#endif
int main(void)
{
    bool b = true;
    return !(b == 1 && false == 0 && true == 1);
}
#elif BUSTER_CASE == 12
#include <stdbool.h>
#define BUSTER_TO_BOOL(value) ((bool)(value))
int main(void)
{
    bool a = BUSTER_TO_BOOL(-5);
    bool b = BUSTER_TO_BOOL(0u);
    bool c = BUSTER_TO_BOOL(0.125);
    return !(a == true && b == false && c == true);
}
#elif BUSTER_CASE == 13
#include <stdbool.h>
int main(void)
{
    _Bool a = (_Bool)512;
    bool b = (bool)0;
    _Bool c = (_Bool)(-0.125f);
    return !(a == 1 && b == false && c == 1);
}
#elif BUSTER_CASE == 14
#include <stdbool.h>
static bool accept(_Bool a, bool b)
{
    return a && b;
}
int main(void)
{
    return !(accept(42, -3.0) == true && accept(0, 0.5) == false && accept(1, 0.0) == false);
}
#elif BUSTER_CASE == 15
#include <stdbool.h>
int main(void)
{
    _Bool a = 0;
    bool b = true;
    a += 4;
    b -= 1;
    return !(a == 1 && b == false);
}
#elif BUSTER_CASE == 16
#include <stdbool.h>
static _Bool file_truth = 256;
static bool file_false = 0;
int main(void)
{
    return !(file_truth == 1 && file_false == false);
}
#else
#error "BUSTER_CASE must be between 1 and 16"
#endif
