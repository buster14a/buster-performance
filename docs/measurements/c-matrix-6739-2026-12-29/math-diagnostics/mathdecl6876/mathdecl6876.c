// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Compile each branch separately. Never link or run these diagnostic controls.
#if BUSTER_CASE == 1
// correct declaration
extern double __builtin_nexttoward(double, long double);
void f(void) { int q; (void)sizeof q; (void)__builtin_nexttoward(1, 1); }
#elif BUSTER_CASE == 2
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_nexttoward(1); }
#elif BUSTER_CASE == 3
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_nexttoward(1, 1, 1); }
#elif BUSTER_CASE == 4
// conflicting declaration
extern int __builtin_nexttoward(int);
#elif BUSTER_CASE == 5
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_nexttoward(1, s); }
#elif BUSTER_CASE == 6
// correct declaration
extern float __builtin_nexttowardf(float, long double);
void f(void) { int q; (void)sizeof q; (void)__builtin_nexttowardf(1, 1); }
#elif BUSTER_CASE == 7
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_nexttowardf(1); }
#elif BUSTER_CASE == 8
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_nexttowardf(1, 1, 1); }
#elif BUSTER_CASE == 9
// conflicting declaration
extern int __builtin_nexttowardf(int);
#elif BUSTER_CASE == 10
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_nexttowardf(1, s); }
#elif BUSTER_CASE == 11
// correct declaration
extern long double __builtin_nexttowardl(long double, long double);
void f(void) { int q; (void)sizeof q; (void)__builtin_nexttowardl(1, 1); }
#elif BUSTER_CASE == 12
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_nexttowardl(1); }
#elif BUSTER_CASE == 13
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_nexttowardl(1, 1, 1); }
#elif BUSTER_CASE == 14
// conflicting declaration
extern int __builtin_nexttowardl(int);
#elif BUSTER_CASE == 15
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_nexttowardl(1, s); }
#elif BUSTER_CASE == 16
// correct declaration
extern double __builtin_scalbln(double, long);
void f(void) { int q; (void)sizeof q; (void)__builtin_scalbln(1, 1); }
#elif BUSTER_CASE == 17
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_scalbln(1); }
#elif BUSTER_CASE == 18
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_scalbln(1, 1, 1); }
#elif BUSTER_CASE == 19
// conflicting declaration
extern int __builtin_scalbln(int);
#elif BUSTER_CASE == 20
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_scalbln(1, s); }
#elif BUSTER_CASE == 21
// correct declaration
extern float __builtin_scalblnf(float, long);
void f(void) { int q; (void)sizeof q; (void)__builtin_scalblnf(1, 1); }
#elif BUSTER_CASE == 22
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_scalblnf(1); }
#elif BUSTER_CASE == 23
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_scalblnf(1, 1, 1); }
#elif BUSTER_CASE == 24
// conflicting declaration
extern int __builtin_scalblnf(int);
#elif BUSTER_CASE == 25
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_scalblnf(1, s); }
#elif BUSTER_CASE == 26
// correct declaration
extern long double __builtin_scalblnl(long double, long);
void f(void) { int q; (void)sizeof q; (void)__builtin_scalblnl(1, 1); }
#elif BUSTER_CASE == 27
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_scalblnl(1); }
#elif BUSTER_CASE == 28
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_scalblnl(1, 1, 1); }
#elif BUSTER_CASE == 29
// conflicting declaration
extern int __builtin_scalblnl(int);
#elif BUSTER_CASE == 30
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_scalblnl(1, s); }
#elif BUSTER_CASE == 31
// correct declaration
extern double __builtin_remquo(double, double, int *);
void f(void) { int q; (void)sizeof q; (void)__builtin_remquo(1, 1, &q); }
#elif BUSTER_CASE == 32
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_remquo(1, 1); }
#elif BUSTER_CASE == 33
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_remquo(1, 1, &q, 1); }
#elif BUSTER_CASE == 34
// conflicting declaration
extern int __builtin_remquo(int);
#elif BUSTER_CASE == 35
// incompatible value
void f(void) { double q; (void)__builtin_remquo(1, 2, &q); }
#elif BUSTER_CASE == 36
// correct declaration
extern float __builtin_remquof(float, float, int *);
void f(void) { int q; (void)sizeof q; (void)__builtin_remquof(1, 1, &q); }
#elif BUSTER_CASE == 37
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_remquof(1, 1); }
#elif BUSTER_CASE == 38
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_remquof(1, 1, &q, 1); }
#elif BUSTER_CASE == 39
// conflicting declaration
extern int __builtin_remquof(int);
#elif BUSTER_CASE == 40
// incompatible value
void f(void) { double q; (void)__builtin_remquof(1, 2, &q); }
#elif BUSTER_CASE == 41
// correct declaration
extern long double __builtin_remquol(long double, long double, int *);
void f(void) { int q; (void)sizeof q; (void)__builtin_remquol(1, 1, &q); }
#elif BUSTER_CASE == 42
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_remquol(1, 1); }
#elif BUSTER_CASE == 43
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_remquol(1, 1, &q, 1); }
#elif BUSTER_CASE == 44
// conflicting declaration
extern int __builtin_remquol(int);
#elif BUSTER_CASE == 45
// incompatible value
void f(void) { double q; (void)__builtin_remquol(1, 2, &q); }
#else
#error Select BUSTER_CASE
#endif
