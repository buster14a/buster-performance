// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Record the compiler macro separately from the public header.
#ifdef READ_LIMITS
#include <limits.h>
#endif

unsigned char widths[] = {
    173,
    __STDC_HOSTED__,
#ifdef __BOOL_WIDTH__
    __BOOL_WIDTH__,
#else
    255,
#endif
#ifdef BOOL_WIDTH
    BOOL_WIDTH,
#else
    255,
#endif
    71,
};
