// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

// Invalid type names and type specifier combinations. Compile only.
#if BUSTER_CASE == 1
_Atomic(int) typeof(double) x;
#elif BUSTER_CASE == 2
typeof(double) _Atomic(int) x;
#elif BUSTER_CASE == 3
typeof(int) __float128 x;
#elif BUSTER_CASE == 4
__float128 typeof(int) x;
#elif BUSTER_CASE == 5
typeof(_Alignas(16) int) x;
#elif BUSTER_CASE == 6
typeof((int)) x;
#elif BUSTER_CASE == 7
typeof(((double))) x;
#elif BUSTER_CASE == 8
typeof_unqual(_Alignas(16) int) x;
#elif BUSTER_CASE == 9
int f(void) { _Atomic(int) typeof(double) x; return 0; }
#elif BUSTER_CASE == 10
int f(void) { typeof(int) __float128 x; return 0; }
#elif BUSTER_CASE == 11
int f(void) { typeof(_Alignas(16) int) x; return 0; }
#elif BUSTER_CASE == 12
int f(void) { typeof((int)) x; return 0; }
#else
#error "define BUSTER_CASE"
#endif
