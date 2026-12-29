// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C23 standard attribute controls. Compile one case with -DBUSTER_CASE=1..16;
// each main returns 0 when its feature works and nonzero on failure.

#if BUSTER_CASE == 1
[[deprecated("use current")]] int legacy(void);
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 2
struct [[deprecated("retired type")]] Retired
{
    int value;
};
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 3
enum LegacyEnum
{
    old_zero [[deprecated("use fresh_zero")]],
    fresh_zero
};
int main(void)
{
    return fresh_zero == 1 ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    [[maybe_unused]] int unused = 4;
    int used = 5;
    return used == 5 ? 0 : 1;
}
#elif BUSTER_CASE == 5
static int select_value(int value, [[maybe_unused]] int ignored)
{
    return value;
}
int main(void)
{
    return select_value(6, 9) == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 6
struct Sample
{
    [[maybe_unused]] int ignored;
    int value;
};
int main(void)
{
    struct Sample sample = { 0, 8 };
    return sample.value == 8 ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    int unused [[maybe_unused]];
    return 0;
}
#elif BUSTER_CASE == 8
[[nodiscard]] static int doubled(int value)
{
    return value * 2;
}
int main(void)
{
    return doubled(7) == 14 ? 0 : 1;
}
#elif BUSTER_CASE == 9
[[nodiscard("check the result")]] static int bumped(int value)
{
    return value + 1;
}
int main(void)
{
    return bumped(8) == 9 ? 0 : 1;
}
#elif BUSTER_CASE == 10
enum [[nodiscard("check tag")]] Tag
{
    tag_zero,
    tag_one
};
int main(void)
{
    return tag_one == 1 ? 0 : 1;
}
#elif BUSTER_CASE == 11
struct [[nodiscard("check result")]] Result
{
    int code;
};
int main(void)
{
    struct Result result = { 0 };
    return result.code;
}
#elif BUSTER_CASE == 12
[[noreturn]] void stop_forever(void)
{
    for (;;)
    {
    }
}
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int result = 0;
    switch (0)
    {
    case 0: [[fallthrough]];
    case 1: result = 2;
    }
    return result != 2;
}
#elif BUSTER_CASE == 14
static int sum3(int a, int b, int c) [[unsequenced]]
{
    return a + b + c;
}
int main(void)
{
    return sum3(1, 2, 3) == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 15
static int times3(int value) [[reproducible]]
{
    return value * 3;
}
int main(void)
{
    return times3(4) == 12 ? 0 : 1;
}
#elif BUSTER_CASE == 16
[[deprecated("old counter"), maybe_unused]] static int old_counter = 0;
int main(void)
{
    return 0;
}
#else
#error BUSTER_CASE must be 1..16
#endif
