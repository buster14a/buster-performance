// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2027 David Gonzalez Martin. See LICENSE and README.md.
// Keep the arguments and results unconditional. Changing just the macros
// cannot make an old memory call into a wide register call.
typedef int V32 __attribute__((vector_size(32)));
typedef int V64 __attribute__((vector_size(64)));

V32 pass32(V32 x)
{
    return x;
}

V64 pass64(V64 x)
{
    return x;
}

double rounded(double x)
{
    return __builtin_floor(x);
}

int population(unsigned x)
{
    return __builtin_popcount(x);
}

struct Pair
{
#ifdef __SSE4_2__
    int other;
    int selected;
#else
    int selected;
    int other;
#endif
};

extern struct Pair pair;

int load_selected(void)
{
    return pair.selected;
}

// Encode absence separately from a user definition with value zero.
#ifndef __PIC__
#define __PIC__ (-1)
#endif
#ifndef __pic__
#define __pic__ (-1)
#endif
#ifndef __PIE__
#define __PIE__ (-1)
#endif
#ifndef __pie__
#define __pie__ (-1)
#endif

int relocation[] = {
    __PIC__,
    __pic__,
    __PIE__,
    __pie__,
};
