// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Compile each branch separately. Never link or run these diagnostic controls.
#if BUSTER_CASE == 1
// correct declaration
extern double __builtin_exp10(double);
void f(void) { int q; (void)sizeof q; (void)__builtin_exp10(1); }
#elif BUSTER_CASE == 2
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_exp10(); }
#elif BUSTER_CASE == 3
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_exp10(1, 1); }
#elif BUSTER_CASE == 4
// conflicting declaration
extern int __builtin_exp10(int);
#elif BUSTER_CASE == 5
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_exp10(s); }
#elif BUSTER_CASE == 6
// correct declaration
extern float __builtin_exp10f(float);
void f(void) { int q; (void)sizeof q; (void)__builtin_exp10f(1); }
#elif BUSTER_CASE == 7
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_exp10f(); }
#elif BUSTER_CASE == 8
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_exp10f(1, 1); }
#elif BUSTER_CASE == 9
// conflicting declaration
extern int __builtin_exp10f(int);
#elif BUSTER_CASE == 10
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_exp10f(s); }
#elif BUSTER_CASE == 11
// correct declaration
extern long double __builtin_exp10l(long double);
void f(void) { int q; (void)sizeof q; (void)__builtin_exp10l(1); }
#elif BUSTER_CASE == 12
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_exp10l(); }
#elif BUSTER_CASE == 13
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_exp10l(1, 1); }
#elif BUSTER_CASE == 14
// conflicting declaration
extern int __builtin_exp10l(int);
#elif BUSTER_CASE == 15
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_exp10l(s); }
#else
#error Select BUSTER_CASE
#endif
