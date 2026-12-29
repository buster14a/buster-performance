// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// GNU17 #pragma pack / _Pragma pack differential controls (Linux x86-64 LP64):
// compile one case with -DBUSTER_CASE=N; main returns 0 iff N has the GNU layout.
#define REC(t) struct t { char c; int i; double d; }
#define LAYOUT(t, sz, al, oi, od) \
    (sizeof(struct t) == (sz) && _Alignof(struct t) == (al) && \
     __builtin_offsetof(struct t, i) == (oi) && \
     __builtin_offsetof(struct t, d) == (od))

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE=1..16"
#elif BUSTER_CASE == 1
#pragma pack(push, p1, 1)
REC(A);
#pragma pack(pop, p1)
REC(B);
int main(void)
{
    return !(LAYOUT(A, 13, 1, 1, 5) && LAYOUT(B, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 2
_Pragma("pack(push, p2, 2)")
REC(A);
_Pragma("pack(pop, p2)")
REC(B);
int main(void)
{
    return !(LAYOUT(A, 14, 2, 2, 6) && LAYOUT(B, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 3
#pragma pack(push, 1)
REC(A);
#pragma pack(push, 2)
REC(B);
#pragma pack(pop)
REC(C);
#pragma pack(pop)
REC(D);
int main(void)
{
    return !(LAYOUT(A, 13, 1, 1, 5) && LAYOUT(B, 14, 2, 2, 6) &&
             LAYOUT(C, 13, 1, 1, 5) && LAYOUT(D, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 4
#pragma pack(push, base, 1)
#pragma pack(push, 2)
#pragma pack(push, 4)
REC(A);
#pragma pack(pop, base)
REC(B);
int main(void)
{
    return !(LAYOUT(A, 16, 4, 4, 8) && LAYOUT(B, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 5
#pragma pack(1)
#pragma pack(push, first)
#pragma pack(push, second, 4)
REC(A);
#pragma pack(pop, first)
REC(B);
#pragma pack()
REC(C);
int main(void)
{
    return !(LAYOUT(A, 16, 4, 4, 8) && LAYOUT(B, 13, 1, 1, 5) &&
             LAYOUT(C, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 6
#pragma pack(push, same, 1)
#pragma pack(push, same, 2)
REC(A);
#pragma pack(pop, same)
REC(B);
#pragma pack(pop, same)
REC(C);
int main(void)
{
    return !(LAYOUT(A, 14, 2, 2, 6) && LAYOUT(B, 13, 1, 1, 5) &&
             LAYOUT(C, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 7
#pragma pack(push, 1)
#pragma pack(push, 2)
#pragma pack()
REC(A);
#pragma pack(pop)
REC(B);
#pragma pack(pop)
REC(C);
int main(void)
{
    return !(LAYOUT(A, 16, 8, 4, 8) && LAYOUT(B, 13, 1, 1, 5) &&
             LAYOUT(C, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 8
REC(Before) before;
#pragma pack(push, across, 1)
REC(During) during;
#pragma pack(pop, across)
REC(After) after;
int main(void)
{
    return !(LAYOUT(Before, 16, 8, 4, 8) && LAYOUT(During, 13, 1, 1, 5) &&
             LAYOUT(After, 16, 8, 4, 8) &&
             sizeof before == 16 && sizeof during == 13 && sizeof after == 16);
}
#elif BUSTER_CASE == 9
#define DO_PRAGMA(x) _Pragma(#x)
DO_PRAGMA(pack(push, m9, 1))
REC(A);
DO_PRAGMA(pack(pop, m9))
DO_PRAGMA(pack(push, 2))
REC(B);
DO_PRAGMA(pack(pop))
REC(C);
int main(void)
{
    return !(LAYOUT(A, 13, 1, 1, 5) && LAYOUT(B, 14, 2, 2, 6) &&
             LAYOUT(C, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 10
#define STR(x) #x
#define XSTR(x) STR(x)
#define PRAGMA(x) _Pragma(XSTR(x))
#define PUSH(tag, n) PRAGMA(pack(push, tag, n))
#define POP(tag) PRAGMA(pack(pop, tag))
PUSH(alpha, 2)
REC(A);
POP(alpha)
REC(B);
int main(void)
{
    return !(LAYOUT(A, 14, 2, 2, 6) && LAYOUT(B, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 11
#pragma pack(2)
#pragma pack(push, keep)
REC(A);
#pragma pack(4)
REC(B);
#pragma pack(pop, keep)
REC(C);
#pragma pack()
REC(D);
int main(void)
{
    return !(LAYOUT(A, 14, 2, 2, 6) && LAYOUT(B, 16, 4, 4, 8) &&
             LAYOUT(C, 14, 2, 2, 6) && LAYOUT(D, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 12
_Pragma("pack(push, 1)")
REC(A);
_Pragma("pack(push, 4)")
REC(B);
_Pragma("pack()")
REC(C);
_Pragma("pack(pop)")
REC(D);
_Pragma("pack(pop)")
REC(E);
int main(void)
{
    return !(LAYOUT(A, 13, 1, 1, 5) && LAYOUT(B, 16, 4, 4, 8) &&
             LAYOUT(C, 16, 8, 4, 8) && LAYOUT(D, 13, 1, 1, 5) &&
             LAYOUT(E, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 13
_Pragma("pack(1)")
_Pragma("pack(push, outer)")
_Pragma("pack(push, 4)")
REC(A);
_Pragma("pack(pop, outer)")
REC(B);
_Pragma("pack()")
REC(C);
int main(void)
{
    return !(LAYOUT(A, 16, 4, 4, 8) && LAYOUT(B, 13, 1, 1, 5) &&
             LAYOUT(C, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 14
#pragma pack(push, rep, 1)
#pragma pack(push, 2)
#pragma pack(push, rep, 4)
REC(A);
#pragma pack(pop, rep)
REC(B);
#pragma pack(pop, rep)
REC(C);
int main(void)
{
    return !(LAYOUT(A, 16, 4, 4, 8) && LAYOUT(B, 14, 2, 2, 6) &&
             LAYOUT(C, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 15
#pragma pack(2)
#pragma pack(push, guard)
#pragma pack()
REC(A);
#pragma pack(push, 4)
REC(B);
#pragma pack(pop)
#pragma pack(pop, guard)
REC(C);
#pragma pack()
REC(D);
int main(void)
{
    return !(LAYOUT(A, 16, 8, 4, 8) && LAYOUT(B, 16, 4, 4, 8) &&
             LAYOUT(C, 14, 2, 2, 6) && LAYOUT(D, 16, 8, 4, 8));
}
#elif BUSTER_CASE == 16
#define DO_PRAGMA(x) _Pragma(#x)
#pragma pack(1)
DO_PRAGMA(pack(push, top))
DO_PRAGMA(pack(push, 4))
REC(A);
DO_PRAGMA(pack(pop, top))
REC(B);
DO_PRAGMA(pack())
REC(C);
int main(void)
{
    return !(LAYOUT(A, 16, 4, 4, 8) && LAYOUT(B, 13, 1, 1, 5) &&
             LAYOUT(C, 16, 8, 4, 8));
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
