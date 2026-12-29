#ifndef BUSTER_CASE
#error "Define BUSTER_CASE to select a case from 1 to 16"
#endif

#if BUSTER_CASE == 1
// GNU named variadic macro with the variadic argument omitted.
#define B1_NAMED(head, rest...) head ":" #rest
#define B1_COUNT(head, rest...) ((head) + (int)sizeof(#rest) - 1)
static int b1_same(const char *left, const char *right)
{
    while (*left != '\0' && *left == *right)
    {
        left++;
        right++;
    }
    return *left == *right;
}
int main(void)
{
    const char *text = B1_NAMED("omitted");
    int count = B1_COUNT(41);
    return (b1_same(text, "omitted:") && count == 41) ? 0 : 1;
}
#elif BUSTER_CASE == 2
// GNU named variadic macro with an explicitly empty variadic argument.
#define B2_NAMED(head, rest...) head ":" #rest
#define B2_COUNT(head, rest...) ((head) + (int)sizeof(#rest) - 1)
static int b2_same(const char *left, const char *right)
{
    while (*left != '\0' && *left == *right)
    {
        left++;
        right++;
    }
    return *left == *right;
}
int main(void)
{
    const char *text = B2_NAMED("empty", );
    int count = B2_COUNT(42, );
    return (b2_same(text, "empty:") && count == 42) ? 0 : 1;
}
#elif BUSTER_CASE == 3
// GNU comma swallowing before __VA_ARGS__.
#define B3_STRINGIFY_IMPL(...) #__VA_ARGS__
#define B3_STRINGIFY(...) B3_STRINGIFY_IMPL(__VA_ARGS__)
#define B3_TOKENS(first, ...) first, ##__VA_ARGS__
#define B3_ARRAY(first, ...) { first, ##__VA_ARGS__ }
static int b3_same(const char *left, const char *right)
{
    while (*left != '\0' && *left == *right)
    {
        left++;
        right++;
    }
    return *left == *right;
}
int main(void)
{
    const char *omitted = B3_STRINGIFY(B3_TOKENS(7));
    const char *explicit_empty = B3_STRINGIFY(B3_TOKENS(7, ));
    const char *present = B3_STRINGIFY(B3_TOKENS(7, 8, 9));
    int values[] = B3_ARRAY(7, 8, 9);
    return (b3_same(omitted, "7") && b3_same(explicit_empty, "7,") && b3_same(present, "7, 8, 9") &&
            (int)(sizeof(values) / sizeof(values[0])) == 3 && values[0] == 7 && values[1] == 8 && values[2] == 9)
               ? 0
               : 1;
}
#elif BUSTER_CASE == 4
// __VA_OPT__ with nonempty, empty, and expands-to-empty variable arguments.
#define B4_EMPTY
#define B4_STRINGIFY_IMPL(...) #__VA_ARGS__
#define B4_STRINGIFY(...) B4_STRINGIFY_IMPL(__VA_ARGS__)
#define B4_BODY(...) __VA_OPT__(included)
#define B4_EMPTY_BODY(...) __VA_OPT__(B4_EMPTY)
#define B4_COMMA(head, ...) head __VA_OPT__(,) __VA_ARGS__
#define B4_IGNORE(...) 0
#define B4_SUM(...) (40 __VA_OPT__(+ 2) + B4_IGNORE(__VA_ARGS__))
static int b4_same(const char *left, const char *right)
{
    while (*left != '\0' && *left == *right)
    {
        left++;
        right++;
    }
    return *left == *right;
}
int main(void)
{
    const char *empty = B4_STRINGIFY(B4_BODY());
    const char *present = B4_STRINGIFY(B4_BODY(1));
    const char *expands_empty = B4_STRINGIFY(B4_BODY(B4_EMPTY));
    const char *empty_body = B4_STRINGIFY(B4_EMPTY_BODY(1));
    int one[] = { B4_COMMA(7) };
    int two[] = { B4_COMMA(7, 8) };
    int explicit_empty[] = { B4_COMMA(7, ) };
    int sum_empty = B4_SUM();
    int sum_present = B4_SUM(1, 2);
    int sum_expands_empty = B4_SUM(B4_EMPTY);
    return (b4_same(empty, "") && b4_same(present, "included") && b4_same(expands_empty, "") &&
            b4_same(empty_body, "") &&
            (int)(sizeof(one) / sizeof(one[0])) == 1 && one[0] == 7 &&
            (int)(sizeof(two) / sizeof(two[0])) == 2 && two[0] == 7 && two[1] == 8 &&
            (int)(sizeof(explicit_empty) / sizeof(explicit_empty[0])) == 1 && explicit_empty[0] == 7 &&
            sum_empty == 40 && sum_present == 42 && sum_expands_empty == 40)
               ? 0
               : 1;
}
#elif BUSTER_CASE == 5
// _Pragma produced by a macro from a direct and a macro-produced operand.
#define B5_STRINGIFY_IMPL(text) #text
#define B5_STRINGIFY(text) B5_STRINGIFY_IMPL(text)
#define B5_DO_PRAGMA(text) _Pragma(#text)
#define B5_PACK_OPERAND pack(push, 1)
#define B5_DO_PRAGMA_EXPANDED(text) _Pragma(B5_STRINGIFY(text))
B5_DO_PRAGMA(pack(push, 1))
struct b5_direct
{
    char first;
    int second;
};
B5_DO_PRAGMA(pack(pop))
B5_DO_PRAGMA_EXPANDED(B5_PACK_OPERAND)
struct b5_expanded
{
    char first;
    int second;
};
B5_DO_PRAGMA_EXPANDED(pack(pop))
int main(void)
{
    return (sizeof(struct b5_direct) == 5 && sizeof(struct b5_expanded) == 5) ? 0 : 1;
}
#elif BUSTER_CASE == 6
// __COUNTER__ expansion, including through an object-like macro and rescan.
#if !defined(__COUNTER__)
#error "BUSTER_CASE 6 requires __COUNTER__"
#endif
#define B6_COUNTER __COUNTER__
#define B6_NEXT() __COUNTER__
#define B6_ID(value) value
#define B6_CAT_IMPL(left, right) left ## right
#define B6_CAT(left, right) B6_CAT_IMPL(left, right)
#if __COUNTER__ != 0
#error "BUSTER_CASE 6 expected the first __COUNTER__ value to be 0"
#endif
#if B6_COUNTER != 1
#error "BUSTER_CASE 6 expected an object-like macro rescan to yield 1"
#endif
int main(void)
{
    int direct = __COUNTER__;
    int through_object = B6_COUNTER;
    int through_rescan = B6_ID(B6_NEXT());
    int B6_CAT(b6_slot_, __COUNTER__) = 17;
    int after_name = __COUNTER__;
    return (direct == 2 && through_object == 3 && through_rescan == 4 && b6_slot_5 == 17 && after_name == 6) ? 0 : 1;
}
#elif BUSTER_CASE == 7
// Direct __has_include operands: a present standard header and a missing header.
#if !defined(__has_include)
#error "BUSTER_CASE 7 requires __has_include"
#endif
#if __has_include(<stdio.h>) != 1
#error "BUSTER_CASE 7 expected __has_include(<stdio.h>) == 1"
#endif
#if __has_include(<buster_pp_vendor_missing_header.h>) != 0
#error "BUSTER_CASE 7 expected the missing header to give 0"
#endif
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 8
// __has_include with macro-produced angled, quoted, and missing operands.
#if !defined(__has_include)
#error "BUSTER_CASE 8 requires __has_include"
#endif
#define B8_ANGLED <stdio.h>
#define B8_ANGLED_ALIAS B8_ANGLED
#define B8_QUOTED "stdio.h"
#define B8_PICK(value) value
#define B8_HEADER_NAME stdio.h
#define B8_MAKE_ANGLED(name) <name>
#define B8_MISSING <buster_pp_vendor_absent_header.h>
#define B8_MISSING_ALIAS B8_MISSING
#if __has_include(B8_ANGLED) != 1
#error "BUSTER_CASE 8 expected a macro-produced angled operand to find <stdio.h>"
#endif
#if __has_include(B8_ANGLED_ALIAS) != 1
#error "BUSTER_CASE 8 expected an alias chain to find <stdio.h>"
#endif
#if __has_include(B8_QUOTED) != 1
#error "BUSTER_CASE 8 expected a macro-produced quoted operand to find stdio.h"
#endif
#if __has_include(B8_PICK(B8_ANGLED_ALIAS)) != 1
#error "BUSTER_CASE 8 expected a function-like macro operand to find <stdio.h>"
#endif
#if __has_include(B8_MAKE_ANGLED(B8_HEADER_NAME)) != 1
#error "BUSTER_CASE 8 expected a constructed header name to find <stdio.h>"
#endif
#if __has_include(B8_MISSING_ALIAS) != 0
#error "BUSTER_CASE 8 expected a macro-produced missing header to give 0"
#endif
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 9
// __has_builtin: two present GCC/Clang builtins and one absent name.
#if !defined(__has_builtin)
#error "BUSTER_CASE 9 requires __has_builtin"
#endif
#if __has_builtin(__builtin_expect) != 1
#error "BUSTER_CASE 9 expected __builtin_expect to be reported"
#endif
#if __has_builtin(__builtin_popcount) != 1
#error "BUSTER_CASE 9 expected __builtin_popcount to be reported"
#endif
#if __has_builtin(__builtin_buster_pp_vendor_missing) != 0
#error "BUSTER_CASE 9 expected an unknown builtin to give 0"
#endif
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 10
// __has_attribute: two present GNU/Clang attributes and one absent name.
#if !defined(__has_attribute)
#error "BUSTER_CASE 10 requires __has_attribute"
#endif
#if __has_attribute(unused) <= 0
#error "BUSTER_CASE 10 expected the unused attribute to be reported"
#endif
#if __has_attribute(deprecated) <= 0
#error "BUSTER_CASE 10 expected the deprecated attribute to be reported"
#endif
#if __has_attribute(buster_pp_vendor_missing) != 0
#error "BUSTER_CASE 10 expected an unknown attribute to give 0"
#endif
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 11
// __has_c_attribute: C23 standard attribute dates and one absent name.
#if !defined(__has_c_attribute)
#error "BUSTER_CASE 11 requires __has_c_attribute"
#endif
#if __has_c_attribute(nodiscard) < 202003L
#error "BUSTER_CASE 11 expected nodiscard >= 202003L"
#endif
#if __has_c_attribute(deprecated) < 201904L
#error "BUSTER_CASE 11 expected deprecated >= 201904L"
#endif
#if __has_c_attribute(maybe_unused) < 202106L
#error "BUSTER_CASE 11 expected maybe_unused >= 202106L"
#endif
#if __has_c_attribute(buster_pp_vendor_missing) != 0
#error "BUSTER_CASE 11 expected an unknown C attribute to give 0"
#endif
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 12
// __BASE_FILE__ is the path of this translation unit, ending in pp_vendor.c.
#if !defined(__BASE_FILE__)
#error "BUSTER_CASE 12 requires __BASE_FILE__"
#endif
_Static_assert(sizeof(__BASE_FILE__) >= sizeof("pp_vendor.c"), "__BASE_FILE__ is too short");
static int b12_ends_with(const char *text, const char *suffix)
{
    const char *text_end = text;
    const char *suffix_end = suffix;
    int ok = 1;
    while (*text_end != '\0')
    {
        text_end++;
    }
    while (*suffix_end != '\0')
    {
        suffix_end++;
    }
    while (ok && suffix_end != suffix)
    {
        suffix_end--;
        if (text_end == text)
        {
            ok = 0;
        }
        else
        {
            text_end--;
            if (*text_end != *suffix_end)
            {
                ok = 0;
            }
        }
    }
    return ok;
}
int main(void)
{
    const char *base = __BASE_FILE__;
    return (base[0] != '\0' && b12_ends_with(base, "pp_vendor.c")) ? 0 : 1;
}
#elif BUSTER_CASE == 13
// __FILE_NAME__ is the basename of this translation unit, pp_vendor.c.
#if !defined(__FILE_NAME__)
#error "BUSTER_CASE 13 requires __FILE_NAME__ (Clang, or GCC 12 and later)"
#endif
_Static_assert(sizeof(__FILE_NAME__) == sizeof("pp_vendor.c"), "__FILE_NAME__ must be pp_vendor.c");
static int b13_same(const char *left, const char *right)
{
    while (*left != '\0' && *left == *right)
    {
        left++;
        right++;
    }
    return *left == *right;
}
int main(void)
{
    return b13_same(__FILE_NAME__, "pp_vendor.c") ? 0 : 1;
}
#elif BUSTER_CASE == 14
// __INCLUDE_LEVEL__ is 0 in the primary source file.
#if !defined(__INCLUDE_LEVEL__)
#error "BUSTER_CASE 14 requires __INCLUDE_LEVEL__"
#endif
#if __INCLUDE_LEVEL__ != 0
#error "BUSTER_CASE 14 expected __INCLUDE_LEVEL__ == 0"
#endif
int main(void)
{
    return __INCLUDE_LEVEL__ == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 15
// GNU __extension__ before a statement expression.
int main(void)
{
    int value = __extension__ ({ int inner = 40; inner + 2; });
    return value == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 16
// Clang's __is_identifier distinguishes ordinary identifiers from keywords.
#if !defined(__is_identifier)
#error "BUSTER_CASE 16 requires Clang's __is_identifier"
#else
#if __is_identifier(plain_name) != 1
#error "BUSTER_CASE 16 expected an ordinary name to give 1"
#endif
#if __is_identifier(int) != 0
#error "BUSTER_CASE 16 expected int to give 0"
#endif
#if __is_identifier(while) != 0
#error "BUSTER_CASE 16 expected while to give 0"
#endif
#if __is_identifier(sizeof) != 0
#error "BUSTER_CASE 16 expected sizeof to give 0"
#endif
int main(void)
{
    return 0;
}
#endif
#else
#error "BUSTER_CASE must be from 1 to 16"
#endif
