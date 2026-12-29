// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Compile each branch separately. Never link or run these diagnostic controls.
#if BUSTER_CASE == 1
// correct declaration
extern double __builtin_exp(double);
void f(void) { int q; (void)sizeof q; (void)__builtin_exp(1); }
#elif BUSTER_CASE == 2
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_exp(); }
#elif BUSTER_CASE == 3
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_exp(1, 1); }
#elif BUSTER_CASE == 4
// conflicting declaration
extern int __builtin_exp(int);
#elif BUSTER_CASE == 5
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_exp(s); }
#elif BUSTER_CASE == 6
// correct declaration
extern float __builtin_expf(float);
void f(void) { int q; (void)sizeof q; (void)__builtin_expf(1); }
#elif BUSTER_CASE == 7
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_expf(); }
#elif BUSTER_CASE == 8
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_expf(1, 1); }
#elif BUSTER_CASE == 9
// conflicting declaration
extern int __builtin_expf(int);
#elif BUSTER_CASE == 10
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_expf(s); }
#elif BUSTER_CASE == 11
// correct declaration
extern long double __builtin_expl(long double);
void f(void) { int q; (void)sizeof q; (void)__builtin_expl(1); }
#elif BUSTER_CASE == 12
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_expl(); }
#elif BUSTER_CASE == 13
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_expl(1, 1); }
#elif BUSTER_CASE == 14
// conflicting declaration
extern int __builtin_expl(int);
#elif BUSTER_CASE == 15
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_expl(s); }
#elif BUSTER_CASE == 16
// correct declaration
extern double __builtin_sqrt(double);
void f(void) { int q; (void)sizeof q; (void)__builtin_sqrt(1); }
#elif BUSTER_CASE == 17
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_sqrt(); }
#elif BUSTER_CASE == 18
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_sqrt(1, 1); }
#elif BUSTER_CASE == 19
// conflicting declaration
extern int __builtin_sqrt(int);
#elif BUSTER_CASE == 20
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_sqrt(s); }
#elif BUSTER_CASE == 21
// correct declaration
extern float __builtin_sqrtf(float);
void f(void) { int q; (void)sizeof q; (void)__builtin_sqrtf(1); }
#elif BUSTER_CASE == 22
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_sqrtf(); }
#elif BUSTER_CASE == 23
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_sqrtf(1, 1); }
#elif BUSTER_CASE == 24
// conflicting declaration
extern int __builtin_sqrtf(int);
#elif BUSTER_CASE == 25
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_sqrtf(s); }
#elif BUSTER_CASE == 26
// correct declaration
extern long double __builtin_sqrtl(long double);
void f(void) { int q; (void)sizeof q; (void)__builtin_sqrtl(1); }
#elif BUSTER_CASE == 27
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_sqrtl(); }
#elif BUSTER_CASE == 28
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_sqrtl(1, 1); }
#elif BUSTER_CASE == 29
// conflicting declaration
extern int __builtin_sqrtl(int);
#elif BUSTER_CASE == 30
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_sqrtl(s); }
#elif BUSTER_CASE == 31
// correct declaration
extern double __builtin_sin(double);
void f(void) { int q; (void)sizeof q; (void)__builtin_sin(1); }
#elif BUSTER_CASE == 32
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_sin(); }
#elif BUSTER_CASE == 33
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_sin(1, 1); }
#elif BUSTER_CASE == 34
// conflicting declaration
extern int __builtin_sin(int);
#elif BUSTER_CASE == 35
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_sin(s); }
#elif BUSTER_CASE == 36
// correct declaration
extern float __builtin_sinf(float);
void f(void) { int q; (void)sizeof q; (void)__builtin_sinf(1); }
#elif BUSTER_CASE == 37
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_sinf(); }
#elif BUSTER_CASE == 38
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_sinf(1, 1); }
#elif BUSTER_CASE == 39
// conflicting declaration
extern int __builtin_sinf(int);
#elif BUSTER_CASE == 40
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_sinf(s); }
#elif BUSTER_CASE == 41
// correct declaration
extern long double __builtin_sinl(long double);
void f(void) { int q; (void)sizeof q; (void)__builtin_sinl(1); }
#elif BUSTER_CASE == 42
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_sinl(); }
#elif BUSTER_CASE == 43
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_sinl(1, 1); }
#elif BUSTER_CASE == 44
// conflicting declaration
extern int __builtin_sinl(int);
#elif BUSTER_CASE == 45
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_sinl(s); }
#elif BUSTER_CASE == 46
// correct declaration
extern double __builtin_trunc(double);
void f(void) { int q; (void)sizeof q; (void)__builtin_trunc(1); }
#elif BUSTER_CASE == 47
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_trunc(); }
#elif BUSTER_CASE == 48
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_trunc(1, 1); }
#elif BUSTER_CASE == 49
// conflicting declaration
extern int __builtin_trunc(int);
#elif BUSTER_CASE == 50
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_trunc(s); }
#elif BUSTER_CASE == 51
// correct declaration
extern float __builtin_truncf(float);
void f(void) { int q; (void)sizeof q; (void)__builtin_truncf(1); }
#elif BUSTER_CASE == 52
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_truncf(); }
#elif BUSTER_CASE == 53
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_truncf(1, 1); }
#elif BUSTER_CASE == 54
// conflicting declaration
extern int __builtin_truncf(int);
#elif BUSTER_CASE == 55
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_truncf(s); }
#elif BUSTER_CASE == 56
// correct declaration
extern long double __builtin_truncl(long double);
void f(void) { int q; (void)sizeof q; (void)__builtin_truncl(1); }
#elif BUSTER_CASE == 57
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_truncl(); }
#elif BUSTER_CASE == 58
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_truncl(1, 1); }
#elif BUSTER_CASE == 59
// conflicting declaration
extern int __builtin_truncl(int);
#elif BUSTER_CASE == 60
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_truncl(s); }
#else
#error Select BUSTER_CASE
#endif
