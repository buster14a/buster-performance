// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* C17 storage-class, linkage, tentative-definition and scope controls (#6739).
 * Compile one case per translation unit with -DBUSTER_CASE=N for N in 1..16.
 */

#if BUSTER_CASE == 1
extern int ext_obj;
int ext_obj = 41;
int main(void)
{
    ext_obj += 1;
    return (ext_obj == 42) ? 0 : 1;
}
#elif BUSTER_CASE == 2
static int internal_obj = 5;
extern int internal_obj;
int main(void)
{
    internal_obj += 2;
    return (internal_obj == 7) ? 0 : 1;
}
#elif BUSTER_CASE == 3
int shared = 19;
int main(void)
{
    extern int shared;
    shared += 3;
    return (shared == 22) ? 0 : 1;
}
#elif BUSTER_CASE == 4
static int hidden = 31;
int main(void)
{
    extern int hidden;
    return (hidden == 31) ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    extern int later_obj;
    return (later_obj == 44) ? 0 : 1;
}
int later_obj = 44;
#elif BUSTER_CASE == 6
int triple(int);
int triple(int x)
{
    return x * 3;
}
int triple(int);
int main(void)
{
    return (triple(7) == 21) ? 0 : 1;
}
#elif BUSTER_CASE == 7
int sum3(int a[3]);
int sum3(int *p)
{
    return p[0] + p[1] + p[2];
}
int main(void)
{
    int v[3] = {4, 5, 6};
    return (sum3(v) == 15) ? 0 : 1;
}
#elif BUSTER_CASE == 8
extern int vals[];
int vals[3] = {2, 4, 6};
extern int vals[3];
_Static_assert(sizeof(vals) == 3 * sizeof(int), "vals size");
int main(void)
{
    return (vals[0] == 2 && vals[1] == 4 && vals[2] == 6) ? 0 : 1;
}
#elif BUSTER_CASE == 9
int zeros[4];
_Static_assert(sizeof(zeros) == 4 * sizeof(int), "zeros size");
int main(void)
{
    return (zeros[0] == 0 && zeros[1] == 0 &&
            zeros[2] == 0 && zeros[3] == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 10
int flex[];
int flex[3];
_Static_assert(sizeof(flex) == 3 * sizeof(int), "flex size");
int main(void)
{
    return (flex[0] == 0 && flex[1] == 0 && flex[2] == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 11
int late_obj;
int late_obj = 13;
int main(void)
{
    late_obj += 1;
    return (late_obj == 14) ? 0 : 1;
}
#elif BUSTER_CASE == 12
int read_zero(void)
{
    static int zero;
    static int arr[3];
    return zero + arr[0] + arr[1] + arr[2];
}
int main(void)
{
    return (read_zero() == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 13
int tick(void)
{
    static int count = 10;
    return count++;
}
int main(void)
{
    int a = tick();
    return (a == 10 && tick() == 11 && tick() == 12) ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    int x = 1;
    int *outer = &x;
    {
        int x = 2;
        *outer += x;
    }
    return (x == 3) ? 0 : 1;
}
#elif BUSTER_CASE == 15
static int count = 100;
int local_count(void)
{
    static int count = 1;
    return count++;
}
int main(void)
{
    return (local_count() == 1 && local_count() == 2 && count == 100) ? 0 : 1;
}
#elif BUSTER_CASE == 16
int outer = 40;
int hide_param(int outer)
{
    return outer + 2;
}
int main(void)
{
    return (hide_param(5) == 7 && outer == 40) ? 0 : 1;
}
#else
#error "define BUSTER_CASE to a value in 1..16"
#endif
