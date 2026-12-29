// C23 language controls selected one per compile with -DBUSTER_CASE=N.

#if BUSTER_CASE == 1
// Unprefixed bool keyword needs no header.
int main(void)
{
    bool flag = 0;
    flag = 1;
    return flag == 1 ? 0 : 1;
}
#elif BUSTER_CASE == 2
// Unprefixed true keyword has the expected nonzero value.
int main(void)
{
    return true == 1 ? 0 : 1;
}
#elif BUSTER_CASE == 3
// Unprefixed false keyword has the expected zero value.
int main(void)
{
    return false == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 4
// Unprefixed alignas keyword over-aligns a local object.
int main(void)
{
    alignas(16) int value = 5;
    unsigned long address = (unsigned long)&value;
    return (address % 16u == 0u && value == 5) ? 0 : 1;
}
#elif BUSTER_CASE == 5
// Unprefixed alignof keyword reports valid alignment.
int main(void)
{
    return (alignof(char) == 1 && alignof(int) >= 1) ? 0 : 1;
}
#elif BUSTER_CASE == 6
// Unprefixed thread_local keyword defines a thread-storage object.
static thread_local int counter = 3;

int main(void)
{
    counter += 4;
    return counter == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 7
// C23 auto infers its type from the initializer.
int main(void)
{
    auto value = 3L;
    return (sizeof(value) == sizeof(long) && value == 3L) ? 0 : 1;
}
#elif BUSTER_CASE == 8
// C23 constexpr object supplies a constant array bound.
constexpr int limit = 5;
static int values[limit];

int main(void)
{
    values[0] = limit;
    return (sizeof(values) / sizeof(values[0]) == 5 && values[0] == 5) ? 0 : 1;
}
#elif BUSTER_CASE == 9
// Binary integer constant uses a 0b prefix.
int main(void)
{
    int mask = 0b10110101;
    return mask == 181 ? 0 : 1;
}
#elif BUSTER_CASE == 10
// Single quotes separate digits in a numeric constant.
int main(void)
{
    int count = 1'234'567;
    return count == 1234567 ? 0 : 1;
}
#elif BUSTER_CASE == 11
// Signed _BitInt(12) stores a negative value.
int main(void)
{
    signed _BitInt(12) value = -123;
    return value == -123 ? 0 : 1;
}
#elif BUSTER_CASE == 12
// Unsigned _BitInt(12) stores its maximum value.
int main(void)
{
    unsigned _BitInt(12) value = 4095;
    return value == 4095 ? 0 : 1;
}
#elif BUSTER_CASE == 13
// Fixed underlying enum type controls representation.
enum Mode : unsigned char
{
    ModeLow = 1,
    ModeHigh = 250,
};

int main(void)
{
    enum Mode mode = ModeHigh;
    return (sizeof(mode) == sizeof(unsigned char) && mode == 250) ? 0 : 1;
}
#elif BUSTER_CASE == 14
// typeof infers a type from an expression.
int main(void)
{
    int seed = 7;
    typeof(seed + 1L) value = 5L;
    return (sizeof(value) == sizeof(long) && value == 5L) ? 0 : 1;
}
#elif BUSTER_CASE == 15
// typeof_unqual removes top-level const from the inferred type.
int main(void)
{
    const int seed = 4;
    typeof_unqual(seed) value = seed;
    value = 9;
    return value == 9 ? 0 : 1;
}
#elif BUSTER_CASE == 16
// Standard C23 [[nodiscard]] attribute on a function.
[[nodiscard]] static int fixed_value(void)
{
    return 8;
}

int main(void)
{
    int value = fixed_value();
    return value == 8 ? 0 : 1;
}
#elif BUSTER_CASE == 17
// Empty initializer zero-initializes every array element.
int main(void)
{
    int values[4] = {};
    return (values[0] == 0 && values[1] == 0 && values[2] == 0 && values[3] == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 18
// Label immediately before a declaration.
int main(void)
{
    int value;
    goto entry;
entry:
    int local;
    local = 6;
    value = local;
    return value == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 19
// Label at the end of a compound statement.
int main(void)
{
    int value = 4;
    if (value == 4)
    {
        goto finished;
finished:
    }
    return value == 4 ? 0 : 1;
}
#elif BUSTER_CASE == 20
// static_assert without a message string.
static_assert(sizeof(int) >= 2);

int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 21
// nullptr is a predefined null pointer constant.
int main(void)
{
    int *pointer = nullptr;
    return (pointer == nullptr && pointer == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 22
// UTF-8 character literal with the u8 prefix.
int main(void)
{
    unsigned int value = u8'A';
    return value == 65u ? 0 : 1;
}
#elif BUSTER_CASE == 23
// Empty parameter list takes no arguments.
static int answer()
{
    return 42;
}

int main(void)
{
    return answer() == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 24
#include <stdarg.h>

// Ellipsis-only parameter list accepts unnamed arguments.
static int first(...)
{
    va_list arguments;
    int value = 0;
    va_start(arguments);
    value = va_arg(arguments, int);
    va_end(arguments);
    return value;
}

int main(void)
{
    return first(7, 9) == 7 ? 0 : 1;
}
#else
#error "define BUSTER_CASE from 1 through 24"
#endif
