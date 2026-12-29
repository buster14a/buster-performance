// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#define DEFINE(name, n) struct name { char c; int i; }; _Static_assert(sizeof(struct name) == (n), "size")
#if BUSTER_CASE == 1 || BUSTER_CASE == 2
#pragma pack(push, outer, 1)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wint-conversion"
DEFINE(A, 5);
#pragma pack(push, inner, 2)
DEFINE(B, 6);
#pragma pack(pop, outer)
DEFINE(C, 8);
int *f(long i) { return i; }
#pragma GCC diagnostic pop
#if BUSTER_CASE == 2
int *g(long i) { return i; }
#endif
#elif BUSTER_CASE == 3 || BUSTER_CASE == 4
#pragma pack(push, outer, 2)
int *f(long i)
{
    DEFINE(A, 6);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wint-conversion"
#pragma pack(push, inner, 1)
    DEFINE(B, 5);
    int *p = i;
#pragma GCC diagnostic pop
    DEFINE(C, 5);
#pragma pack(pop, inner)
    DEFINE(D, 6);
#if BUSTER_CASE == 4
    p = i;
#endif
    return p;
}
DEFINE(E, 6);
#pragma pack(pop, outer)
DEFINE(F, 8);
#elif BUSTER_CASE == 5 || BUSTER_CASE == 6
_Pragma("GCC diagnostic push")
_Pragma("GCC diagnostic ignored \"-Wincompatible-pointer-types\"")
_Pragma("pack(push, marker, 1)")
int *f(float *p)
{
    DEFINE(A, 5);
    _Pragma("pack(push, other, 2)")
    DEFINE(B, 6);
    _Pragma("pack(pop, marker)")
    DEFINE(C, 8);
    return p;
}
DEFINE(D, 8);
_Pragma("GCC diagnostic pop")
#if BUSTER_CASE == 6
int *g(float *p) { return p; }
#endif
#elif BUSTER_CASE == 7 || BUSTER_CASE == 8
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wint-conversion"
#pragma pack(push, first, 1)
#pragma GCC diagnostic pop
#pragma pack(push, second, 2)
DEFINE(A, 6);
#pragma pack(pop, first)
DEFINE(B, 8);
#if BUSTER_CASE == 8
int *g(long i) { return i; }
#endif
#else
#error "define BUSTER_CASE in 1..8"
#endif
