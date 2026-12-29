// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Compile each branch separately. Never link or run these diagnostic controls.
#if BUSTER_CASE == 1
// correct declaration
extern double __builtin_roundeven(double);
void f(void) { int q; (void)sizeof q; (void)__builtin_roundeven(1); }
#elif BUSTER_CASE == 2
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_roundeven(); }
#elif BUSTER_CASE == 3
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_roundeven(1, 1); }
#elif BUSTER_CASE == 4
// conflicting declaration
extern int __builtin_roundeven(int);
#elif BUSTER_CASE == 5
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_roundeven(s); }
#elif BUSTER_CASE == 6
// correct declaration
extern float __builtin_roundevenf(float);
void f(void) { int q; (void)sizeof q; (void)__builtin_roundevenf(1); }
#elif BUSTER_CASE == 7
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_roundevenf(); }
#elif BUSTER_CASE == 8
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_roundevenf(1, 1); }
#elif BUSTER_CASE == 9
// conflicting declaration
extern int __builtin_roundevenf(int);
#elif BUSTER_CASE == 10
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_roundevenf(s); }
#elif BUSTER_CASE == 11
// correct declaration
extern long double __builtin_roundevenl(long double);
void f(void) { int q; (void)sizeof q; (void)__builtin_roundevenl(1); }
#elif BUSTER_CASE == 12
// too few
void f(void) { int q; (void)sizeof q; (void)__builtin_roundevenl(); }
#elif BUSTER_CASE == 13
// too many
void f(void) { int q; (void)sizeof q; (void)__builtin_roundevenl(1, 1); }
#elif BUSTER_CASE == 14
// conflicting declaration
extern int __builtin_roundevenl(int);
#elif BUSTER_CASE == 15
// incompatible value
struct S { int k; };
void f(void) { struct S s = { 0 }; (void)__builtin_roundevenl(s); }
#else
#error Select BUSTER_CASE
#endif
