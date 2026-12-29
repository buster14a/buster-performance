// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

#if BUSTER_CASE == 1
#include <stddef.h>
#elif BUSTER_CASE == 2
#define __need_size_t
#include <stddef.h>
#include <stdint.h>
#include <limits.h>
_Static_assert(SIZE_WIDTH == sizeof(size_t) * CHAR_BIT, "size width");
#elif BUSTER_CASE == 3
#define __need_ptrdiff_t
#include <stddef.h>
#include <stdint.h>
#include <limits.h>
_Static_assert(PTRDIFF_WIDTH == sizeof(ptrdiff_t) * CHAR_BIT, "difference width");
#elif BUSTER_CASE == 4
typedef typeof(nullptr) my_nullptr_t;
_Static_assert(sizeof(my_nullptr_t) == sizeof(void *), "null pointer type");
#elif BUSTER_CASE == 5
#define __need_nullptr_t
#include <stddef.h>
_Static_assert(sizeof(nullptr_t) == sizeof(void *), "null pointer typedef");
#elif BUSTER_CASE == 6
#include <stdint.h>
#include <limits.h>
_Static_assert(PTRDIFF_WIDTH == sizeof(__PTRDIFF_TYPE__) * CHAR_BIT, "difference width");
_Static_assert(SIZE_WIDTH == sizeof(__SIZE_TYPE__) * CHAR_BIT, "size width");
#else
#error "define BUSTER_CASE"
#endif

int main(void) { return 0; }
