// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// No deferred definition has an asm name when the walk starts. A new
// untagged extern precedes the first calls to targets on both sides.

#define STUB(n) static inline int unused_##n(int x) { return x; }
#define TEN(n) STUB(n##0) STUB(n##1) STUB(n##2) STUB(n##3) STUB(n##4) \
               STUB(n##5) STUB(n##6) STUB(n##7) STUB(n##8) STUB(n##9)
TEN(1) TEN(2) TEN(3) TEN(4) TEN(5)
STUB(60) STUB(61) STUB(62) STUB(63) STUB(64) STUB(65)
#if !DESCENDING
STUB(66) STUB(67) STUB(68)
#endif
#if MORE >= 1
STUB(71)
#endif
#if MORE >= 2
STUB(72)
#endif

static inline int bottom(int x) { return x + 7; }
static inline int forward(int x);
static inline int emit(int x)
{
#if HIDDEN
    extern int bridge(int) __asm__("block_target") __attribute__((visibility("hidden")));
#else
    extern int bridge(int) __asm__("block_target");
#endif
    int a = bridge(x);
    int b = forward(a);
    return bottom(b) + 1;
}
static inline int forward(int x) { return 3*x; }
static inline int last(int x) { return 2*x + 5; }

int exercise(int x)
{
    return emit(x) + last(x);
}
