// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// #6810: GCC/Clang push_macro and pop_macro conformance controls (-DBUSTER_CASE=1..16).
#if BUSTER_CASE == 1
#define BUSTER_C1_VALUE 11
#pragma push_macro("BUSTER_C1_VALUE")
#undef BUSTER_C1_VALUE
#define BUSTER_C1_VALUE 29
#pragma pop_macro("BUSTER_C1_VALUE")
int main(void)
{
    return BUSTER_C1_VALUE != 11;
}
#elif BUSTER_CASE == 2
#define BUSTER_C2_ADD(a, b) ((a) + (b))
#pragma push_macro("BUSTER_C2_ADD")
#undef BUSTER_C2_ADD
#define BUSTER_C2_ADD(a, b) ((a) * (b))
#pragma pop_macro("BUSTER_C2_ADD")
int main(void)
{
    return BUSTER_C2_ADD(6, 7) != 13;
}
#elif BUSTER_CASE == 3
#define BUSTER_C3_VALUE 17
_Pragma("push_macro(\"BUSTER_C3_VALUE\")")
#undef BUSTER_C3_VALUE
#define BUSTER_C3_VALUE 3
_Pragma("pop_macro(\"BUSTER_C3_VALUE\")")
int main(void)
{
    return BUSTER_C3_VALUE != 17;
}
#elif BUSTER_CASE == 4
#define BUSTER_C4_PRAGMA(...) _Pragma(#__VA_ARGS__)
#define BUSTER_C4_SCALE(x) ((x) * 2)
BUSTER_C4_PRAGMA(push_macro("BUSTER_C4_SCALE"))
#undef BUSTER_C4_SCALE
#define BUSTER_C4_SCALE(x) ((x) * 3)
BUSTER_C4_PRAGMA(pop_macro("BUSTER_C4_SCALE"))
int main(void)
{
    return BUSTER_C4_SCALE(9) != 18;
}
#elif BUSTER_CASE == 5
#pragma push_macro("BUSTER_C5_ABSENT")
#define BUSTER_C5_ABSENT 5
#pragma pop_macro("BUSTER_C5_ABSENT")
int main(void)
{
#ifdef BUSTER_C5_ABSENT
    return 1;
#endif
    return 0;
}
#elif BUSTER_CASE == 6
_Pragma("push_macro(\"BUSTER_C6_ABSENT\")")
#define BUSTER_C6_ABSENT 6
_Pragma("pop_macro(\"BUSTER_C6_ABSENT\")")
int main(void)
{
#ifdef BUSTER_C6_ABSENT
    return 1;
#endif
    return 0;
}
#elif BUSTER_CASE == 7
#define BUSTER_C7_VALUE 1
#pragma push_macro("BUSTER_C7_VALUE")
#undef BUSTER_C7_VALUE
#define BUSTER_C7_VALUE 2
#pragma push_macro("BUSTER_C7_VALUE")
#undef BUSTER_C7_VALUE
#define BUSTER_C7_VALUE 3
#pragma pop_macro("BUSTER_C7_VALUE")
#pragma pop_macro("BUSTER_C7_VALUE")
int main(void) { return BUSTER_C7_VALUE != 1; }
#elif BUSTER_CASE == 8
#define BUSTER_C8_VALUE 4
_Pragma("push_macro(\"BUSTER_C8_VALUE\")")
#undef BUSTER_C8_VALUE
#define BUSTER_C8_VALUE 5
_Pragma("push_macro(\"BUSTER_C8_VALUE\")")
#undef BUSTER_C8_VALUE
#define BUSTER_C8_VALUE 6
_Pragma("pop_macro(\"BUSTER_C8_VALUE\")")
_Static_assert(BUSTER_C8_VALUE == 5, "BUSTER_C8 nested restore");
int main(void) { _Pragma("pop_macro(\"BUSTER_C8_VALUE\")") return BUSTER_C8_VALUE != 4; }
#elif BUSTER_CASE == 9
#define BUSTER_C9_MIX(x) ((x) + 7)
#pragma push_macro("BUSTER_C9_MIX")
#undef BUSTER_C9_MIX
#define BUSTER_C9_MIX 99
#pragma pop_macro("BUSTER_C9_MIX")
int main(void)
{
    return BUSTER_C9_MIX(5) != 12;
}
#elif BUSTER_CASE == 10
#define BUSTER_C10_PRAGMA(x) _Pragma(#x)
#define BUSTER_C10_MIX 23
BUSTER_C10_PRAGMA(push_macro("BUSTER_C10_MIX"))
#undef BUSTER_C10_MIX
#define BUSTER_C10_MIX(x) ((x) * 2)
BUSTER_C10_PRAGMA(pop_macro("BUSTER_C10_MIX"))
int main(void)
{
    return BUSTER_C10_MIX != 23;
}
#elif BUSTER_CASE == 11
#define BUSTER_C11_A 1
#define BUSTER_C11_B 2
#pragma push_macro("BUSTER_C11_A")
#pragma push_macro("BUSTER_C11_B")
#undef BUSTER_C11_A
#define BUSTER_C11_A 10
#pragma pop_macro("BUSTER_C11_B")
_Static_assert(BUSTER_C11_A == 10 && BUSTER_C11_B == 2, "BUSTER_C11 nested state");
#pragma pop_macro("BUSTER_C11_A")
int main(void) { return BUSTER_C11_A != 1 || BUSTER_C11_B != 2; }
#elif BUSTER_CASE == 12
#define BUSTER_C12_A 3
#define BUSTER_C12_B 4
_Pragma("push_macro(\"BUSTER_C12_A\")")
_Pragma("push_macro(\"BUSTER_C12_B\")")
#undef BUSTER_C12_B
#define BUSTER_C12_B 40
_Pragma("pop_macro(\"BUSTER_C12_A\")")
_Static_assert(BUSTER_C12_A == 3 && BUSTER_C12_B == 40, "BUSTER_C12 nested state");
_Pragma("pop_macro(\"BUSTER_C12_B\")")
int main(void) { return BUSTER_C12_A != 3 || BUSTER_C12_B != 4; }
#elif BUSTER_CASE == 13
#define BUSTER_C13_STR(x) #x
#pragma push_macro("BUSTER_C13_STR")
#undef BUSTER_C13_STR
#define BUSTER_C13_STR(x) "no"
#pragma pop_macro("BUSTER_C13_STR")
int main(void)
{
    return sizeof(BUSTER_C13_STR(alpha)) != 6 || BUSTER_C13_STR(alpha)[0] != 'a';
}
#elif BUSTER_CASE == 14
#define BUSTER_C14_CAT(a, b) a##b
#pragma push_macro("BUSTER_C14_CAT")
#undef BUSTER_C14_CAT
#define BUSTER_C14_CAT(a, b) 0
#pragma pop_macro("BUSTER_C14_CAT")
int main(void)
{
    return BUSTER_C14_CAT(4, 2) != 42;
}
#elif BUSTER_CASE == 15
#define BUSTER_C15_TARGET 8
#define BUSTER_C15_ALIAS BUSTER_C15_TARGET
#pragma push_macro("BUSTER_C15_ALIAS")
#undef BUSTER_C15_ALIAS
#define BUSTER_C15_ALIAS 1
#pragma pop_macro("BUSTER_C15_ALIAS")
#undef BUSTER_C15_TARGET
#define BUSTER_C15_TARGET 9
int main(void) { return BUSTER_C15_ALIAS != 9; }
#elif BUSTER_CASE == 16
#define BUSTER_C16_LIST(...) { __VA_ARGS__ }
#pragma push_macro("BUSTER_C16_LIST")
#undef BUSTER_C16_LIST
#define BUSTER_C16_LIST(...) { 0 }
#pragma pop_macro("BUSTER_C16_LIST")
static int buster_c16_values[] = BUSTER_C16_LIST(2, 4, 6);
int main(void)
{
    return sizeof(buster_c16_values) != 3 * sizeof(buster_c16_values[0]) || buster_c16_values[0] != 2 || buster_c16_values[1] != 4 || buster_c16_values[2] != 6;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
