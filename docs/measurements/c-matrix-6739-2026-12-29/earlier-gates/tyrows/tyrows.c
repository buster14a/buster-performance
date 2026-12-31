// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

// Each evaluated variably modified expression designates matching live storage.
// The bound is read only after the declaration is complete.
static int check(int n)
{
    int i = 0;
#if BUSTER_CASE == 1
    int a[3] = {0};
    _Atomic(int (*)[3]) slot = &a;
    typeof_unqual(*(_Atomic(int (*)[n + i++]) *)&slot) p = &a;
    int bytes = (int)sizeof *p;
    return bytes != (int)sizeof a || i != 1;
#elif BUSTER_CASE == 2
    const _Atomic(int *) a[3] = {0};
    typeof_unqual(*(const _Atomic(int *) (*)[n + i++])&a) b;
    int bytes = (int)sizeof b;
    return bytes != (int)sizeof a || i != 1;
#elif BUSTER_CASE == 3
    int a[3] = {0};
    typeof_unqual((_Atomic(int (*)[n + i++])){ &a }) p = &a;
    int bytes = (int)sizeof *p;
    return bytes != (int)sizeof a || i != 1;
#elif BUSTER_CASE == 4
    typedef int aligned_int __attribute__((aligned(4)));
    const aligned_int a[3] = {1, 2, 3};
    typeof_unqual(*(const aligned_int (*)[n + i++])&a) b;
    int bytes = (int)sizeof b;
    return bytes != (int)sizeof a || i != 1;
#elif BUSTER_CASE == 5
    int a[3] = {0};
    int (*q)[3] = &a;
    _Atomic(int (**)[3]) slot = &q;
    typeof_unqual(*(_Atomic(int (**)[n + i++]) *)&slot) p = &q;
    int bytes = (int)sizeof **p;
    return bytes != (int)sizeof a || i != 1;
#elif BUSTER_CASE == 6
    int a[3] = {0};
    int (* const slot)[3] = &a;
    typeof_unqual(*(int (* const *)[n + i++])&slot) p = &a;
    int bytes = (int)sizeof *p;
    return bytes != (int)sizeof a || i != 1;
#elif BUSTER_CASE == 7
    const int a[3][2] = {{0}};
    typeof_unqual(*(const int (*)[n + i++][2])&a) b;
    int bytes = (int)sizeof b;
    return bytes != (int)sizeof a || i != 1;
#elif BUSTER_CASE == 8
    const _Atomic(int *) a[3][2] = {{0}};
    typeof_unqual(*(const _Atomic(int *) (*)[n + i++][2])&a) b;
    int bytes = (int)sizeof b;
    return bytes != (int)sizeof a || i != 1;
#elif BUSTER_CASE == 9
    const int a[3] = {0};
    typeof_unqual(*(const int (*)[n + i++])&a) b;
    int bytes = (int)sizeof b;
    return bytes != (int)sizeof a || i != 1;
#elif BUSTER_CASE == 10
    int a[3] = {0};
    int (*q)[3] = &a;
    int (**slot)[3] = &q;
    typeof_unqual(*(int (***)[n + i++])&slot) p = &q;
    int bytes = (int)sizeof **p;
    return bytes != (int)sizeof a || i != 1;
#else
#error "define BUSTER_CASE"
#endif
}

int main(void)
{
    return check(3);
}
