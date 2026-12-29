// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* Differential controls for __builtin_powi, __builtin_powif, and __builtin_powil.
   Compile and link one case with -DBUSTER_CASE=1..16. */

#if BUSTER_CASE == 1
int main(void) {
    volatile double x = 3.0;
    volatile int n = 4;
    volatile double r = __builtin_powi(x, n);
    int bad = _Generic(__builtin_powi(x, n), double: 0, default: 1);
    return bad || r != 81.0;
}
#elif BUSTER_CASE == 2
int main(void) {
    volatile float x = 3.0f;
    volatile int n = 4;
    volatile float r = __builtin_powif(x, n);
    int bad = _Generic(__builtin_powif(x, n), float: 0, default: 1);
    return bad || r != 81.0f;
}
#elif BUSTER_CASE == 3
int main(void) {
    volatile long double x = 3.0L;
    volatile int n = 4;
    volatile long double r = __builtin_powil(x, n);
    int bad = _Generic(__builtin_powil(x, n), long double: 0, default: 1);
    return bad || r != 81.0L;
}
#elif BUSTER_CASE == 4
int main(void) {
    volatile double x = 2.0;
    volatile int n = -3;
    volatile double r = __builtin_powi(x, n);
    return r != 0.125;
}
#elif BUSTER_CASE == 5
int main(void) {
    volatile float x = 2.0f;
    volatile int n = -4;
    volatile float r = __builtin_powif(x, n);
    return r != 0.0625f;
}
#elif BUSTER_CASE == 6
int main(void) {
    volatile long double x = 2.0L;
    volatile int n = -5;
    volatile long double r = __builtin_powil(x, n);
    return r != 0.03125L;
}
#elif BUSTER_CASE == 7
int main(void) {
    volatile double x = -1.0;
    volatile int odd = 3, even = 4;
    volatile double a = __builtin_powi(x, odd);
    volatile double b = __builtin_powi(x, even);
    return a != -1.0 || b != 1.0;
}
#elif BUSTER_CASE == 8
int main(void) {
    volatile float x = -1.0f;
    volatile int odd = -3, even = -2;
    volatile float a = __builtin_powif(x, odd);
    volatile float b = __builtin_powif(x, even);
    return a != -1.0f || b != 1.0f;
}
#elif BUSTER_CASE == 9
int main(void) {
    volatile long double x = -1.0L;
    volatile int odd = 5, even = 6;
    volatile long double a = __builtin_powil(x, odd);
    volatile long double b = __builtin_powil(x, even);
    return a != -1.0L || b != 1.0L;
}
#elif BUSTER_CASE == 10
int main(void) {
    volatile unsigned u = ~0u;
    volatile int n = 1;
    volatile double r = __builtin_powi(u, n);
    return r != (double)u;
}
#elif BUSTER_CASE == 11
int main(void) {
    volatile unsigned u = 2147483648u;
    volatile int n = 1;
    volatile float r = __builtin_powif(u, n);
    return r != (float)u;
}
#elif BUSTER_CASE == 12
int main(void) {
    volatile unsigned long long u = ~0ULL;
    volatile int n = 1;
    volatile long double r = __builtin_powil(u, n);
    return r != (long double)u;
}
#elif BUSTER_CASE == 13
int main(void) {
    volatile double d = 2.0;
    volatile float f = 2.0f;
    volatile long double ld = 2.0L;
    int nb = 0, ne = 0;
    volatile double rd = __builtin_powi((nb++, d), (ne += 2));
    volatile float rf = __builtin_powif((nb++, f), (ne += 3));
    volatile long double rl = __builtin_powil((nb++, ld), (ne += 4));
    return nb != 3 || ne != 9 || rd != 4.0 || rf != 32.0f || rl != 512.0L;
}
#elif BUSTER_CASE == 14
int main(void) {
    volatile double dz = 0.0;
    volatile float fz = -3.5f;
    volatile long double lz = 0.0L;
    volatile int z = 0;
    volatile double rd = __builtin_powi(dz, z);
    volatile float rf = __builtin_powif(fz, z);
    volatile long double rl = __builtin_powil(lz, z);
    return rd != 1.0 || rf != 1.0f || rl != 1.0L;
}
#elif BUSTER_CASE == 15
#include <limits.h>
int main(void) {
    volatile int n = INT_MIN;
    volatile double d = -1.0;
    volatile double r = __builtin_powi(d, n);
    return r != 1.0;
}
#elif BUSTER_CASE == 16
#include <limits.h>
int main(void) {
    volatile int n = INT_MIN;
    volatile float f = -1.0f;
    volatile long double ld = -1.0L;
    volatile float rf = __builtin_powif(f, n);
    volatile long double rl = __builtin_powil(ld, n);
    return rf != 1.0f || rl != 1.0L;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
