// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Supplemental differential controls for #6739: C17 composite types across
// compatible redeclarations, selected with -DBUSTER_CASE=1..16 on LP64.
#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE in 1..16"
#elif BUSTER_CASE == 1
int vals[];
int vals[4];
_Static_assert(sizeof vals == 16, "tentative int[4] completion");
int main(void)
{
    return (vals[0] == 0 && vals[3] == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 2
extern long ys[];
long ys[3] = {11L, 22L, 33L};
_Static_assert(sizeof ys == 24, "external long[3] completion");
int main(void)
{
    return (ys[0] == 11L && ys[2] == 33L) ? 0 : 1;
}
#elif BUSTER_CASE == 3
extern short grid[][3];
short grid[2][3] = {{1, 2, 3}, {4, 5, 6}};
_Static_assert(sizeof grid == 12, "short[2][3] completion");
int main(void)
{
    return (grid[0][1] == 2 && grid[1][2] == 6) ? 0 : 1;
}
#elif BUSTER_CASE == 4
extern int *ptrs[];
static int px = 7;
static int py = 9;
int *ptrs[2] = {&px, &py};
_Static_assert(sizeof ptrs == 16, "pointer array completion");
int main(void)
{
    return (*ptrs[0] == 7 && *ptrs[1] == 9) ? 0 : 1;
}
#elif BUSTER_CASE == 5
typedef int Row[3];
extern Row rows[2];
int rows[][3] = {{1, 2, 3}, {4, 5, 6}};
_Static_assert(sizeof rows == 24, "typedef row array completion");
int main(void)
{
    return (sizeof rows[0] == 12 && rows[1][2] == 6) ? 0 : 1;
}
#elif BUSTER_CASE == 6
extern char msg[];
char msg[6] = "hello";
_Static_assert(sizeof msg == 6, "string array completion");
int main(void)
{
    return (msg[0] == 'h' && msg[5] == '\0') ? 0 : 1;
}
#elif BUSTER_CASE == 7
extern const int limits[];
const int limits[3] = {2, 4, 6};
_Static_assert(sizeof limits == 12, "const int[3] completion");
int main(void)
{
    return (limits[0] == 2 && limits[2] == 6) ? 0 : 1;
}
#elif BUSTER_CASE == 8
extern int many[];
extern int many[];
int many[5] = {1, 2, 3, 4, 5};
_Static_assert(sizeof many == 20, "repeated int[5] completion");
int main(void)
{
    return (many[0] == 1 && many[4] == 5) ? 0 : 1;
}
#elif BUSTER_CASE == 9
static int pick(int a[3]);
static int pick(int *a)
{
    return a[1];
}
int main(void)
{
    int v[3] = {10, 20, 30};
    return (_Generic(&pick, int (*)(int *): 1, default: 0) && pick(v) == 20) ? 0 : 1;
}
#elif BUSTER_CASE == 10
static int edge(int a[3][4]);
static int edge(int (*p)[4])
{
    return p[2][3];
}
int main(void)
{
    int m[3][4] = {{1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}};
    return (_Generic(&edge, int (*)(int (*)[4]): 1, default: 0) && edge(m) == 12) ? 0 : 1;
}
#elif BUSTER_CASE == 11
static int at_least(int a[static 3]);
static int at_least(int *p)
{
    return p[0] + p[2];
}
int main(void)
{
    int v[3] = {4, 5, 6};
    return (_Generic(&at_least, int (*)(int *): 1, default: 0) && at_least(v) == 10) ? 0 : 1;
}
#elif BUSTER_CASE == 12
static int first_const(const int a[4]);
static int first_const(const int *p)
{
    return p[0];
}
int main(void)
{
    int v[4] = {8, 9, 10, 11};
    return (_Generic(&first_const, int (*)(const int *): 1, default: 0) && first_const(v) == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 13
static int total(int a[const 3]);
static int total(int *const p)
{
    return p[0] + p[1] + p[2];
}
int main(void)
{
    int v[3] = {1, 2, 3};
    return total(v) == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 14
typedef int List[5];
static int sum_list(List xs);
static int sum_list(int *p)
{
    return p[0] + p[4];
}
int main(void)
{
    return (_Generic(&sum_list, int (*)(int *): 1, default: 0) && sum_list((int[5]){2, 3, 4, 5, 6}) == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 15
typedef int Triple[3];
static int corner(Triple *g);
static int corner(int (*g)[3])
{
    return g[1][2];
}
int main(void)
{
    return (_Generic(&corner, int (*)(int (*)[3]): 1, default: 0) && corner((Triple[2]){{1, 2, 3}, {4, 5, 6}}) == 6) ? 0 : 1;
}
#elif BUSTER_CASE == 16
static int apply(int f(int), int x);
static int apply(int (*f)(int), int x)
{
    return f == 0 ? x : 0;
}
int main(void)
{
    return (_Generic(&apply, int (*)(int (*)(int), int): 1, default: 0) && apply(0, 6) == 6) ? 0 : 1;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
