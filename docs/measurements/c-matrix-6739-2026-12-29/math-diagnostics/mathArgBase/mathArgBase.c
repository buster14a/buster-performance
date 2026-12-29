// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Compile-only checks for three existing library builtins.
struct S { int k; };
#if BUSTER_CASE == 1
void f(void) { struct S s = { 0 }; (void)__builtin_sqrt(s); }
#elif BUSTER_CASE == 2
void f(void) { struct S s = { 0 }; (void)__builtin_scalbn(1.0, s); }
#elif BUSTER_CASE == 3
void f(void) { double q; (void)__builtin_frexp(1.0, &q); }
#elif BUSTER_CASE == 4
extern int __builtin_sqrt(int);
#elif BUSTER_CASE == 5
extern int __builtin_scalbn(int);
#elif BUSTER_CASE == 6
extern int __builtin_frexp(int);
#else
#error Select BUSTER_CASE
#endif
