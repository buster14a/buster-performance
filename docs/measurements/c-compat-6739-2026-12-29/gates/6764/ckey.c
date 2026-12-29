// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Positive C23 keyword controls: build with -DBUSTER_CASE=1..16.

#ifndef BUSTER_CASE
#error "define BUSTER_CASE to select one control"
#endif

#if BUSTER_CASE == 1
// bool is a type keyword without <stdbool.h>.
int main(void)
{
    bool value = 0;
    bool *pointer = &value;
    int type_matches = _Generic(value, bool: 1, default: 0);
    return type_matches && pointer && *pointer == 0 ? 0 : BUSTER_CASE;
}
#elif BUSTER_CASE == 2
// Conversions to bool produce only 0 and 1.
int main(void)
{
    bool zero = 0;
    bool nonzero = 7;
    bool fraction = 0.25;
    return zero == 0 && nonzero == 1 && fraction == 1 && (bool)-3 == 1 ? 0 : BUSTER_CASE;
}
#elif BUSTER_CASE == 3
// true has type bool and value 1.
int main(void)
{
    bool flag = true;
    int type_matches = _Generic(true, bool: 1, default: 0);
    return type_matches && flag && true == 1 && (true ? 4 : 0) == 4 ? 0 : BUSTER_CASE;
}
#elif BUSTER_CASE == 4
// false has type bool and value 0.
int main(void)
{
    bool flag = false;
    int type_matches = _Generic(false, bool: 1, default: 0);
    return type_matches && !flag && false == 0 && (false || 3) && !(false && 3) ? 0 : BUSTER_CASE;
}
#elif BUSTER_CASE == 5
// true and false work in preprocessor expressions without includes.
#if !true || false || (true != 1) || (false != 0) || (true + false != 1)
#error "wrong true or false value in preprocessor expression"
#endif
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 6
// bool, true, and false are keywords, not macros, without includes.
#ifdef bool
#error "bool must not be a macro"
#endif
#ifdef true
#error "true must not be a macro"
#endif
#ifdef false
#error "false must not be a macro"
#endif
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 7
// alignas raises a file-scope object's alignment.
alignas(16) char file_aligned;
int main(void)
{
    return ((unsigned long)&file_aligned % 16u) == 0 ? 0 : BUSTER_CASE;
}
#elif BUSTER_CASE == 8
// alignas accepts a type name at block scope.
int main(void)
{
    alignas(long double) char block_aligned;
    return ((unsigned long)&block_aligned % 16u) == 0 ? 0 : BUSTER_CASE;
}
#elif BUSTER_CASE == 9
// alignof is a file-scope integer constant expression.
enum
{
    align_int = alignof(int),
    align_double = alignof(double)
};
char align_array[alignof(double)];
int main(void)
{
    return align_int == 4 && align_double == 8 && sizeof(align_array) == 8u ? 0 : BUSTER_CASE;
}
#elif BUSTER_CASE == 10
// alignof works in block-scope expressions.
int main(void)
{
    unsigned long char_align = alignof(char);
    unsigned long int_align = alignof(int);
    unsigned long double_align = alignof(double);
    return char_align == 1u && int_align == 4u && double_align == 8u ? 0 : BUSTER_CASE;
}
#elif BUSTER_CASE == 11
// thread_local declares a file-scope thread-local object.
thread_local int file_value = 11;
int main(void)
{
    int initial = file_value;
    file_value = initial + 4;
    return initial == 11 && file_value == 15 ? 0 : BUSTER_CASE;
}
#elif BUSTER_CASE == 12
// static thread_local declares a block-scope thread-local object.
int main(void)
{
    static thread_local int block_value = 5;
    int initial = block_value;
    block_value = initial + 6;
    return initial == 5 && block_value == 11 ? 0 : BUSTER_CASE;
}
#elif BUSTER_CASE == 13
// static_assert accepts a condition and message at either scope.
static_assert(sizeof(int) == 4, "int width");
int main(void)
{
    static_assert(2 + 2 == 4, "arithmetic");
    return sizeof(int) == 4 ? 0 : BUSTER_CASE;
}
#elif BUSTER_CASE == 14
// static_assert accepts the message omitted at either scope.
static_assert(sizeof(char) == 1);
int main(void)
{
    static_assert(1 + 1 == 2);
    return sizeof(char) == 1 ? 0 : BUSTER_CASE;
}
#elif BUSTER_CASE == 15
// A (void) prototype and pointer specify no parameters.
static int with_void(void);
static int with_void(void)
{
    return 7;
}
int main(void)
{
    int (*pointer)(void) = with_void;
    return with_void() == 7 && pointer() == 7 ? 0 : BUSTER_CASE;
}
#elif BUSTER_CASE == 16
// An empty () prototype also specifies no parameters.
static int empty_parens();
static int empty_parens()
{
    return 9;
}
int main(void)
{
    int (*with_void)(void) = empty_parens;
    int (*empty)() = empty_parens;
    return empty_parens() == 9 && with_void() == 9 && empty() == 9 ? 0 : BUSTER_CASE;
}
#else
#error "BUSTER_CASE must be between 1 and 16"
#endif
