// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C23 __VA_OPT__ differential controls for #6739. Compile one case at a time
// with -DBUSTER_CASE=1..16; each main returns 0 exactly when its case passes.

#if BUSTER_CASE == 1
#define CV1(x, ...) (x __VA_OPT__(+ 30))
int main(void)
{
    return !(CV1(12) == 12 && CV1(12, 0) == 42);
}
#elif BUSTER_CASE == 2
#define CV2(x, ...) (x __VA_OPT__(+ 30))
int main(void)
{
    return !(CV2(12, ) == 12 && CV2(12, /* empty */) == 12);
}
#elif BUSTER_CASE == 3
#define CV3(...) (5 __VA_OPT__())
int main(void)
{
    return !(CV3() == 5 && CV3(1) == 5);
}
#elif BUSTER_CASE == 4
#define CV4_EMPTY
#define CV4_ID(x) x
#define CV4(x, ...) (x __VA_OPT__(+ 40))
int main(void)
{
    return !(CV4(2, CV4_EMPTY) == 2 && CV4(2, CV4_ID(CV4_EMPTY)) == 2 && CV4(2, 0) == 42);
}
#elif BUSTER_CASE == 5
#define CV5(...) (0 __VA_OPT__(+ 5))
int main(void)
{
    return !(CV5() == 0 && CV5(()) == 5 && CV5((1, 2)) == 5);
}
#elif BUSTER_CASE == 6
#define CV6(...) 0 __VA_OPT__(, __VA_ARGS__)
int main(void)
{
    int none[] = { CV6() };
    int some[] = { CV6(7, 9) };
    return !(sizeof none == sizeof(int) && sizeof some == 3 * sizeof(int) && some[1] == 7 && some[2] == 9);
}
#elif BUSTER_CASE == 7
#define CV7(x, ...) ((x) __VA_OPT__(+ (x)))
int main(void)
{
    return !(CV7(21) == 21 && CV7(21, 0) == 42);
}
#elif BUSTER_CASE == 8
#define CV8(x, ...) (0 __VA_OPT__(+ (int)sizeof(#x)))
int main(void)
{
    return !(CV8(ignored) == 0 && CV8(alpha, 1) == 6);
}
#elif BUSTER_CASE == 9
#define CV9(...) (0 __VA_OPT__(+ (int)sizeof(#__VA_ARGS__)))
int main(void)
{
    return !(CV9() == 0 && CV9(alpha) == 6);
}
#elif BUSTER_CASE == 10
#define CV10(a, b, ...) (0 __VA_OPT__(+ ((a ## b) == 42)))
int main(void)
{
    int answer = 42;
    return !(CV10(answ, er, 1) == 1 && CV10(x, y) == 0);
}
#elif BUSTER_CASE == 11
#define CV11(a, b, ...) a ## __VA_OPT__(b)
int main(void)
{
    int foobar = 42;
    int solo = 7;
    return !(CV11(foo, bar, 1) == 42 && CV11(solo, ignored) == 7);
}
#elif BUSTER_CASE == 12
#define CV12_TWICE(x) ((x) + (x))
#define CV12(...) (0 __VA_OPT__(+ CV12_TWICE(__VA_ARGS__)))
int main(void)
{
    return !(CV12() == 0 && CV12(21) == 42);
}
#elif BUSTER_CASE == 13
#define CV13_VALUE 42
#define CV13(a, b, ...) (0 __VA_OPT__(+ a ## b))
int main(void)
{
    return !(CV13(CV13_, VALUE, 1) == 42 && CV13(no, thing) == 0);
}
#elif BUSTER_CASE == 14
#define CV14(...) (0 __VA_OPT__(+ 1))
int main(void)
{
    return !(CV14(,) == 1 && CV14(0) == 1 && CV14() == 0);
}
#elif BUSTER_CASE == 15
#define CV15(x, ...) (((x) __VA_OPT__(+ 1)) __VA_OPT__(* 2))
int main(void)
{
    return !(CV15(3) == 3 && CV15(3, 0) == 8);
}
#elif BUSTER_CASE == 16
#define CV16_INNER(...) (0 __VA_OPT__(+ __VA_ARGS__))
#define CV16(x, ...) (x + CV16_INNER(__VA_ARGS__))
int main(void)
{
    return !(CV16(40, 2) == 42 && CV16(40) == 40);
}
#else
#error "define BUSTER_CASE to an integer from 1 to 16"
#endif
