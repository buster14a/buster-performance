// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* C17 6.6 address constants and static initializers; select one control with -DBUSTER_CASE=1..16. */

#if BUSTER_CASE == 1
static int values[4] = {10, 20, 30, 40};
static int *const middle = values + 2;
static int *const end = values + 4;
int main(void)
{
    return (*middle == 30 && middle == &values[2] && end == &values[4]) ? 0 : 1;
}
#elif BUSTER_CASE == 2
struct Pair
{
    int v[3];
};
static struct Pair pair = {{2, 4, 6}};
static int *const second = &pair.v[1];
int main(void)
{
    return (*second == 4 && second == pair.v + 1 && pair.v[2] == 6) ? 0 : 1;
}
#elif BUSTER_CASE == 3
static int cells[3][2] = {{1, 2}, {3, 4}, {5, 6}};
static int *const picks[3] = {&cells[0][1], &cells[1][0], cells[2]};
int main(void)
{
    return (*picks[0] == 2 && *picks[1] == 3 && picks[2] == cells[2] && picks[2][1] == 6) ? 0 : 1;
}
#elif BUSTER_CASE == 4
static int grid[2][3] = {{1, 2, 3}, {4, 5, 6}};
static int (*const row0)[3] = &grid[0];
static int (*const rows_end)[3] = grid + 2;
int main(void)
{
    return ((*row0)[2] == 3 && row0 == grid && rows_end == &grid[2]) ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    static int vals[3] = {2, 5, 8};
    static int *const p = vals + 1;
    return (*p == 5 && p[-1] == 2 && p[1] == 8 && p == &vals[1]) ? 0 : 1;
}
#elif BUSTER_CASE == 6
struct Cell
{
    int v[2];
};
int main(void)
{
    static struct Cell cell = {{7, 9}};
    static int *const p = &cell.v[1];
    return (*p == 9 && cell.v[0] == 7 && p == cell.v + 1) ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    static int vals[3] = {10, 20, 30};
    static int *const end_add = vals + 3;
    static int *const end_index = &vals[3];
    return (end_add == end_index && end_add - vals == 3 && end_add[-1] == 30) ? 0 : 1;
}
#elif BUSTER_CASE == 8
static int bump(int x)
{
    return x + 2;
}
_Static_assert(_Generic(bump, int (*)(int): 1, default: 0), "function designator conversion");
static int (*const fn)(int) = bump;
int main(void)
{
    return (fn(3) == 5 && fn == bump && fn == &bump) ? 0 : 1;
}
#elif BUSTER_CASE == 9
static int inc(int x)
{
    return x + 1;
}
static int (*const fns[2])(int) = {inc, &inc};
int main(void)
{
    return (fns[0](7) == 8 && fns[1](7) == 8 && fns[0] == &inc) ? 0 : 1;
}
#elif BUSTER_CASE == 10
static int negate(int x)
{
    return -x;
}
int main(void)
{
    static int (*const fp)(int) = &negate;
    return (fp(5) == -5 && fp == negate) ? 0 : 1;
}
#elif BUSTER_CASE == 11
static int *const null_zero = 0;
static int *const null_cast = (int *)0;
static void (*const null_fn)(void) = (void *)0;
int main(void)
{
    static int *const local_null = 0;
    return (null_zero == 0 && null_cast == 0 && null_fn == 0 && local_null == null_zero) ? 0 : 1;
}
#elif BUSTER_CASE == 12
static int nums[5] = {10, 20, 30, 40, 50};
static int *const p0 = nums + 0;
static int *const p1 = &nums[3] - 2;
static int *const p2 = &nums[sizeof(int) - 1];
static int *const p3 = nums + (sizeof(nums) / sizeof(nums[0]) - 1);
int main(void)
{
    return (*p0 == 10 && *p1 == 20 && *p2 == 40 && *p3 == 50 && p3 - p1 == 3) ? 0 : 1;
}
#elif BUSTER_CASE == 13
static int items[4] = {11, 22, 33, 44};
static int *const same = &*items;
static int *const shifted = (int *)&*items + 2;
static int *const casted = (int *)(&items[3]);
int main(void)
{
    return (*same == 11 && *shifted == 33 && *casted == 44 && same == items && casted - shifted == 1) ? 0 : 1;
}
#elif BUSTER_CASE == 14
struct Table
{
    int *row[4];
};
static int buf[4] = {2, 4, 6, 8};
static struct Table table = {.row = {buf, buf + 2, &buf[3], buf + 4}};
int main(void)
{
    return (table.row[0][1] == 4 && *table.row[1] == 6 && table.row[2] == &buf[3] && table.row[3] == buf + 4) ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    static int data[3] = {5, 6, 7};
    static int *const table[5] = {data, &data[1], data + 2, &data[3], 0};
    return (table[0][1] == 6 && *table[1] == 6 && *table[2] == 7 && table[3] == data + 3 && table[4] == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 16
static int arr[4] = {1, 2, 3, 4};
_Static_assert(_Generic(arr, int *: 1, default: 0), "array designator conversion");
static int (*const whole)[4] = &arr;
static int *const last = &arr[3];
int main(void)
{
    return (whole == &arr && (*whole)[2] == 3 && *last == 4 && whole[0][1] == 2) ? 0 : 1;
}
#else
#error "Define BUSTER_CASE to 1 through 16"
#endif
