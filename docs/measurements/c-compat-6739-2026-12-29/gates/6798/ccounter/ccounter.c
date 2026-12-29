// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Supplemental GNU17 differential controls for #6739: __COUNTER__ sequences
// and macro expansion. Build one case with -DBUSTER_CASE=1..16.

#if BUSTER_CASE == 1
enum { CC_V0 = __COUNTER__, CC_V1 = __COUNTER__, CC_V2 = __COUNTER__ };
int main(void)
{
    return !(CC_V0 == 0 && CC_V1 == 1 && CC_V2 == 2);
}
#elif BUSTER_CASE == 2
int cc_file = __COUNTER__;
int main(void)
{
    int cc_local = __COUNTER__;
    int cc_array[2] = { __COUNTER__, __COUNTER__ };
    return !(cc_file == 0 && cc_local == 1 && cc_array[0] == 2 && cc_array[1] == 3);
}
#elif BUSTER_CASE == 3
enum { CC_EARLY = __COUNTER__ };
int cc_snapshot = CC_EARLY;
int main(void)
{
    int cc_late = __COUNTER__;
    return !(CC_EARLY == 0 && cc_snapshot == 0 && cc_late == 1);
}
#elif BUSTER_CASE == 4
#define CC_DUP(x) ((x) * 10 + (x))
int main(void)
{
    int cc_dup = CC_DUP(__COUNTER__);
    int cc_next = __COUNTER__;
    return !(cc_dup == 0 && cc_next == 1);
}
#elif BUSTER_CASE == 5
#define CC_FIRST() __COUNTER__
#define CC_TWICE(x) ((x) + 100 * (x))
int main(void)
{
    int cc_skip = __COUNTER__;
    int cc_value = CC_TWICE(CC_FIRST() + 1);
    int cc_next = __COUNTER__;
    return !(cc_skip == 0 && cc_value == 202 && cc_next == 2);
}
#elif BUSTER_CASE == 6
#define CC_BODY(x) ((x) * 100 + __COUNTER__)
int main(void)
{
    int cc_value = CC_BODY(__COUNTER__);
    int cc_next = __COUNTER__;
    return !(cc_value == 1 && cc_next == 2);
}
#elif BUSTER_CASE == 7
#if __COUNTER__ == 0
enum { CC_PICK = __COUNTER__ };
#else
enum { CC_PICK = -1 };
#endif
int main(void)
{
    return !(CC_PICK == 1);
}
#elif BUSTER_CASE == 8
#if __COUNTER__ == 0
enum { CC_PICK = __COUNTER__ };
#else
enum { CC_PICK = __COUNTER__ };
#endif
int main(void)
{
    return !(CC_PICK == 1 && __COUNTER__ == 2);
}
#elif BUSTER_CASE == 9
#define CC_DROP(x) 7
int main(void)
{
    int cc_value = CC_DROP(__COUNTER__);
    int cc_next = __COUNTER__;
    return !(cc_value == 7 && cc_next == 0);
}
#elif BUSTER_CASE == 10
#define CC_KEEP(a, ...) ((a) + 1)
int main(void)
{
    int cc_value = CC_KEEP(__COUNTER__, __COUNTER__, __COUNTER__);
    int cc_next = __COUNTER__;
    return !(cc_value == 1 && cc_next == 1);
}
#elif BUSTER_CASE == 11
#define CC_DROP_INNER(a, b) (b)
#define CC_DROP_OUTER(a, b) CC_DROP_INNER(a, b)
int main(void)
{
    int cc_value = CC_DROP_OUTER(__COUNTER__, 9);
    int cc_next = __COUNTER__;
    return !(cc_value == 9 && cc_next == 1);
}
#elif BUSTER_CASE == 12
#define CC_STR(x) #x
#define CC_XSTR(x) CC_STR(x)
int main(void)
{
    const char cc_raw[] = CC_STR(__COUNTER__);
    const char cc_exp[] = CC_XSTR(__COUNTER__);
    int cc_next = __COUNTER__;
    return !(cc_raw[2] == 'C' && cc_raw[10] == '_' && cc_raw[11] == '\0' && cc_exp[0] == '0' && cc_exp[1] == '\0' && cc_next == 1);
}
#elif BUSTER_CASE == 13
#define CC_PASTE_(a, b) a##b
#define CC_PASTE(a, b) CC_PASTE_(a, b)
int main(void)
{
    int cc_number = CC_PASTE(1, __COUNTER__);
    int cc_next = __COUNTER__;
    return !(cc_number == 10 && cc_next == 1);
}
#elif BUSTER_CASE == 14
#define CC_PASTE_RAW(a, b) a##b
#define CC_STR_(x) #x
#define CC_STR(x) CC_STR_(x)
int main(void)
{
    const char cc_raw[] = CC_STR(CC_PASTE_RAW(x_, __COUNTER__));
    int cc_next = __COUNTER__;
    return !(cc_raw[3] == '_' && cc_raw[4] == 'C' && cc_raw[13] == '\0' && cc_next == 0);
}
#elif BUSTER_CASE == 15
#define CC_CAT_(a, b) a##b
#define CC_CAT(a, b) CC_CAT_(a, b)
#define CC_LOCAL() CC_CAT(cc_local_, __COUNTER__)
int main(void)
{
    int CC_LOCAL() = 3;
    int CC_LOCAL() = 4;
    return !(cc_local_0 == 3 && cc_local_1 == 4);
}
#elif BUSTER_CASE == 16
#if (0 && __COUNTER__ / 0) || (1 || __COUNTER__ / 0)
int cc_result = __COUNTER__;
#else
int cc_result = -1;
#endif
int main(void)
{
    return !(cc_result == 2);
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
