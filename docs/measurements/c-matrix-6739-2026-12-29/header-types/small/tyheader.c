// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

#ifndef TEST_HEADER
#define TEST_HEADER 0
#endif
#if TEST_HEADER
#include <x86intrin.h>
#include <cpuid.h>
#else
static inline int test_local_op(int a) { return a + 1; }
#endif

#if TEST_HEADER
#define test_local_op __bsrd
#endif
typedef int Un(int);
typedef int (*Ptr)(int);
typedef int (*Other)(double);
#if BUSTER_CASE == 1
#define EXPR _Generic(&test_local_op, Ptr: 1, default: 0)
#elif BUSTER_CASE == 2
#define EXPR _Generic(&test_local_op, int (*)(int): 1, default: 0)
#elif BUSTER_CASE == 3
#define EXPR _Generic(&test_local_op, Other: 0, default: 1)
#elif BUSTER_CASE == 4
#define EXPR __builtin_types_compatible_p(__typeof__(test_local_op), int (int))
#elif BUSTER_CASE == 5
#define EXPR __builtin_types_compatible_p(__typeof__(&test_local_op), int (*)(int))
#elif BUSTER_CASE == 6
#define EXPR __builtin_types_compatible_p(__typeof__(test_local_op), Un)
#elif BUSTER_CASE == 7
#define EXPR __builtin_types_compatible_p(__typeof__(&test_local_op), Ptr)
#elif BUSTER_CASE == 8
#define EXPR (!__builtin_types_compatible_p(__typeof__(&test_local_op), Other))
#else
#error "define BUSTER_CASE"
#endif
#if FORM == 1
static const unsigned char value[] = { EXPR };
int main(void) { return value[0] != 1; }
#elif FORM == 2
_Static_assert(EXPR, "signature");
int main(void) { return 0; }
#elif FORM == 3
int main(void) { return (EXPR) != 1; }
#else
#error "define FORM"
#endif
