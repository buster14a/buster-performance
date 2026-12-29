/*
 * C23 constexpr conformance controls for #6771.
 * Select exactly one test with -DBUSTER_CASE=1..16; each case is standalone.
 */

#if BUSTER_CASE == 1
/* File-scope scalar constexpr with constant expression uses. */
constexpr int answer = 42;
static int cells[answer];

_Static_assert(answer == 42, "file-scope constexpr value");
_Static_assert((int)(sizeof cells / sizeof cells[0]) == 42, "file-scope constexpr array bound");

int main(void)
{
    return answer == 42 && (int)(sizeof cells / sizeof cells[0]) == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 2
/* Block-scope scalar constexpr with a block-scope array bound. */
int main(void)
{
    constexpr int width = 5;
    int row[width] = {1, 2, 3, 4, 5};

    _Static_assert(width == 5, "block-scope constexpr value");
    return row[0] == 1 && row[4] == 5 && (int)(sizeof row / sizeof row[0]) == 5 ? 0 : 1;
}
#elif BUSTER_CASE == 3
/* File-scope unsigned and long long arithmetic constant expressions. */
constexpr unsigned int mask = (1u << 12) - 1u;
constexpr long long total = 1000LL * 1000LL + 7LL;

_Static_assert(mask == 4095u, "unsigned constexpr value");
_Static_assert(total == 1000007LL, "long long constexpr value");

int main(void)
{
    return mask == 4095u && total == 1000007LL ? 0 : 1;
}
#elif BUSTER_CASE == 4
/* File-scope and block-scope floating-point constexpr objects. */
constexpr double ratio = 1.25;
constexpr float half = 0.5f;

int main(void)
{
    constexpr double local = 2.5;
    return ratio == 1.25 && half == 0.5f && local == 2.5 ? 0 : 1;
}
#elif BUSTER_CASE == 5
/* Constexpr object of enumeration type. */
enum mode {
    MODE_OFF = 0,
    MODE_ON = 3,
    MODE_HOLD = 7
};

constexpr enum mode default_mode = (enum mode)MODE_HOLD;
_Static_assert(default_mode == MODE_HOLD, "constexpr enum object");

int main(void)
{
    return default_mode == MODE_HOLD ? 0 : 1;
}
#elif BUSTER_CASE == 6
/* Constexpr object used in an enumeration constant definition. */
constexpr int enum_base = 10;

enum values {
    FIRST = enum_base,
    SECOND = enum_base + 4,
    THIRD = enum_base + 8
};

constexpr enum values chosen = (enum values)SECOND;
_Static_assert(chosen == SECOND, "constexpr enum definition and object");

int main(void)
{
    return chosen == SECOND && FIRST == 10 && THIRD == 18 ? 0 : 1;
}
#elif BUSTER_CASE == 7
/* Block-scope and file-scope constexpr objects as switch labels. */
constexpr int alternate_case = 9;

int main(void)
{
    constexpr int chosen_case = 4;
    int result = 0;

    switch (chosen_case) {
    case chosen_case:
        result = alternate_case == 9 ? 0 : 1;
        break;
    case alternate_case:
        result = 2;
        break;
    default:
        result = 3;
        break;
    }
    return result;
}
#elif BUSTER_CASE == 8
/* File-scope constexpr array dimensions and element values. */
constexpr int primes[5] = {2, 3, 5, 7, 11};
static int prime_bound[sizeof primes / sizeof primes[0]];

_Static_assert((int)(sizeof prime_bound / sizeof prime_bound[0]) == 5, "constexpr array extent");

int main(void)
{
    return primes[1] == 3 && primes[3] == 7 && (int)(sizeof prime_bound / sizeof prime_bound[0]) == 5 ? 0 : 1;
}
#elif BUSTER_CASE == 9
/* Block-scope constexpr array dimensions and runtime indexing. */
int main(void)
{
    constexpr int table[3] = {4, 8, 12};
    int cells[sizeof table / sizeof table[0]] = {0};

    _Static_assert(sizeof table == 3 * sizeof(int), "block-scope constexpr array");
    return table[0] == 4 && table[1] == 8 && table[2] == 12 && (int)(sizeof cells / sizeof cells[0]) == 3 ? 0 : 1;
}
#elif BUSTER_CASE == 10
/* File-scope constexpr structure with member constant expression use. */
struct pair {
    int left;
    int right;
};

constexpr struct pair origin = {3, 5};
static int struct_bound[origin.right];

_Static_assert(origin.left == 3, "constexpr struct left member");
_Static_assert(origin.right == 5, "constexpr struct right member");
_Static_assert((int)(sizeof struct_bound / sizeof struct_bound[0]) == 5, "constexpr struct member bound");

int main(void)
{
    return origin.left == 3 && origin.right == 5 && (int)(sizeof struct_bound / sizeof struct_bound[0]) == 5 ? 0 : 1;
}
#elif BUSTER_CASE == 11
/* Block-scope constexpr structure with member array bound and switch label. */
struct point {
    int x;
    int y;
};

int main(void)
{
    constexpr struct point p = {6, 2};
    int cells[p.x] = {0};
    int result = 0;

    _Static_assert(p.y == 2, "block-scope constexpr struct member");
    switch (p.y) {
    case p.y:
        result = (int)(sizeof cells / sizeof cells[0]) == 6 ? 0 : 1;
        break;
    default:
        result = 2;
        break;
    }
    return result;
}
#elif BUSTER_CASE == 12
/* Constexpr structure containing an array, with nested member use. */
struct box {
    int values[3];
    int count;
};

constexpr struct box packed = {{4, 5, 6}, 3};

_Static_assert(sizeof packed.values == 3 * sizeof(int), "constexpr nested array extent");
_Static_assert(packed.count == 3, "constexpr struct count member");

int main(void)
{
    return packed.values[0] == 4 && packed.values[1] == 5 && packed.values[2] == 6 && packed.count == 3 ? 0 : 1;
}
#elif BUSTER_CASE == 13
/* Constexpr object is const-qualified, checked with _Generic. */
constexpr int fixed_value = 7;

int main(void)
{
    int mutable_value = 7;
    int fixed_is_const = _Generic(&fixed_value, const int *: 1, default: 0);
    int mutable_is_plain = _Generic(&mutable_value, int *: 1, default: 0);

    return fixed_is_const == 1 && mutable_is_plain == 1 && fixed_value == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 14
/* Alignment specifier on a constexpr object. */
#include <stdint.h>

_Alignas(16) constexpr int aligned_value = 9;

int main(void)
{
    uintptr_t address = (uintptr_t)&aligned_value;
    return address % 16u == 0u && aligned_value == 9 ? 0 : 1;
}
#elif BUSTER_CASE == 15
/* Address of a file-scope constexpr object is a static initializer constant. */
constexpr int target = 27;
static const int *const target_address = &target;

int main(void)
{
    return target_address == &target && *target_address == 27 ? 0 : 1;
}
#elif BUSTER_CASE == 16
/* Pointer constexpr object initialized by a null pointer constant. */
constexpr int *empty_pointer = 0;

int main(void)
{
    int *copy = empty_pointer;
    return empty_pointer == 0 && copy == 0 ? 0 : 1;
}
#else
#error "define BUSTER_CASE to an integer from 1 through 16"
#endif
