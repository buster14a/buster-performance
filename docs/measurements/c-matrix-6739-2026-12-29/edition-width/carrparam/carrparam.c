// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#if BUSTER_CASE == 1
static int fifth(int a[static 5])
{
    return a[0] + a[4];
}
int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};
    return fifth(a) == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 2
static int last_n(int n, int a[static n])
{
    return a[n - 1];
}
int main(void)
{
    int a[6] = {1, 2, 3, 4, 5, 6};
    return last_n(6, a) == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 3
static int set_and_sum(int a[const 2])
{
    a[1] = 7;
    return a[0] + a[1];
}
int main(void)
{
    int a[2] = {3, 4};
    return set_and_sum(a) == 10 ? 0 : 1;
}
#elif BUSTER_CASE == 4
static int pick_restrict(int a[restrict], int b[restrict])
{
    return a[1] + b[0];
}
int main(void)
{
    int a[2] = {1, 2};
    int b[2] = {3, 4};
    return pick_restrict(a, b) == 5 ? 0 : 1;
}
#elif BUSTER_CASE == 5
static int pick_volatile(int a[volatile 3])
{
    return a[2];
}
int main(void)
{
    int a[3] = {4, 5, 6};
    return pick_volatile(a) == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 6
static int sum_star(int n, int a[*]);
static int sum_star(int n, int a[n])
{
    return a[0] + a[n - 1];
}
int main(void)
{
    int a[4] = {2, 4, 6, 8};
    return sum_star(4, a) == 10 ? 0 : 1;
}
#elif BUSTER_CASE == 7
static int second_last(int cols, int (*rows)[cols])
{
    return rows[1][cols - 1];
}
int main(void)
{
    int a[2][3] = {{1, 2, 3}, {4, 5, 6}};
    return second_last(3, a) == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 8
static int last_cell(int rows, int cols, int a[][cols])
{
    return a[rows - 1][cols - 1];
}
int main(void)
{
    int a[2][3] = {{1, 2, 3}, {4, 5, 6}};
    return last_cell(2, 3, a) == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 9
static int corners(int rows, int cols, int a[rows][cols])
{
    return a[0][0] + a[rows - 1][cols - 1];
}
int main(void)
{
    int a[2][3] = {{1, 2, 3}, {4, 5, 6}};
    return corners(2, 3, a) == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 10
static int fixed_col(int a[][3], int row)
{
    return a[row][2];
}
int main(void)
{
    int a[2][3] = {{1, 2, 3}, {4, 5, 6}};
    return fixed_col(a, 1) == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 11
static int read_const(const int a[3])
{
    return a[2];
}
int main(void)
{
    const int a[3] = {7, 8, 9};
    return read_const(a) == 9 ? 0 : 1;
}
#elif BUSTER_CASE == 12
static int bump_last(int a[const static 4])
{
    a[3] += 1;
    return a[0] + a[3];
}
int main(void)
{
    int a[4] = {1, 2, 3, 4};
    return bump_last(a) == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 13
static int weigh_four(int a[static restrict 4])
{
    return a[0] + 2 * a[3];
}
int main(void)
{
    int a[4] = {2, 3, 4, 5};
    return weigh_four(a) == 12 ? 0 : 1;
}
#elif BUSTER_CASE == 14
static int sum_array(int a[], int n)
{
    return a[0] + a[n - 1];
}
int main(void)
{
    int a[4] = {1, 2, 3, 4};
    int (*fp)(int *, int) = sum_array;
    return fp(a, 4) == 5 ? 0 : 1;
}
#elif BUSTER_CASE == 15
static int second_of_five(int a[5])
{
    return a[1];
}
int main(void)
{
    int a[5] = {3, 1, 4, 1, 5};
    int (*fp)(int [5]) = second_of_five;
    return fp(a) == 1 ? 0 : 1;
}
#elif BUSTER_CASE == 16
static int vla_bound(int n, int a[n + 1])
{
    return a[n];
}
int main(void)
{
    int a[4] = {5, 6, 7, 8};
    return vla_bound(3, a) == 8 ? 0 : 1;
}
#else
#error "BUSTER_CASE must be an integer from 1 to 16"
#endif
