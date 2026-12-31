// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* ISO C23 nullptr/nullptr_t controls; compile with -DBUSTER_CASE=1..16. */
#if BUSTER_CASE == 1
int main(void)
{
    int *ip = nullptr;
    void *vp = nullptr;
    if (ip != nullptr || vp != nullptr) return 1;
    return 0;
}
#elif BUSTER_CASE == 2
int main(void)
{
    int (*fp)(int) = nullptr;
    void (*vp)(void) = nullptr;
    if (fp == nullptr && vp == nullptr) return 0;
    return 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int *ip = nullptr;
    int (*fp)(void) = nullptr;
    if (ip != nullptr || nullptr != ip) return 1;
    if (fp != nullptr || nullptr != fp) return 2;
    return 0;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int *ip = nullptr;
    int (*fp)(void) = nullptr;
    if ((_Bool)nullptr || (_Bool)ip || (_Bool)fp) return 1;
    return 0;
}
#elif BUSTER_CASE == 5
int main(void)
{
    if (_Generic(nullptr, int: 1, default: 0)) return 1;
    if (!_Generic(0, int: 1, default: 0)) return 2;
    if (_Generic(nullptr, void *: 1, default: 0)) return 3;
    return 0;
}
#elif BUSTER_CASE == 6
int main(void)
{
    int *ip = 0;
    void *vp = (void *)0;
    if (ip != nullptr || nullptr != ip) return 1;
    if (vp != nullptr || nullptr != vp) return 2;
    return 0;
}
#elif BUSTER_CASE == 7
int main(void)
{
    int x = 0;
    int *ip = &x;
    int *a = 1 ? nullptr : ip;
    int *b = 0 ? ip : nullptr;
    if (!_Generic(1 ? nullptr : ip, int *: 1, default: 0)) return 1;
    return a != nullptr || b != nullptr;
}
#elif BUSTER_CASE == 8
int main(void)
{
    int (*fp)(int) = nullptr;
    int (*a)(int) = 1 ? nullptr : fp;
    int (*b)(int) = 0 ? fp : nullptr;
    if (!_Generic(0 ? fp : nullptr, int (*)(int): 1, default: 0)) return 1;
    return a != nullptr || b != nullptr;
}
#elif BUSTER_CASE == 9
int main(void)
{
    if (_Generic(nullptr, int: 0, _Bool: 0, default: 1) != 1) return 1;
    if (_Generic(nullptr, char *: 0, int (*)(void): 0, default: 1) != 1) return 2;
    return 0;
}
#elif BUSTER_CASE == 10
int *gp = nullptr;
int (*gf)(int) = nullptr;
int main(void)
{
    const int *cp = nullptr;
    if (gp != nullptr || gf != nullptr || cp != nullptr) return 1;
    return 0;
}
#elif BUSTER_CASE == 11
#include <stddef.h>
int main(void)
{
    nullptr_t np = nullptr;
    void *vp = np;
    void *qn = NULL;
    if (vp != nullptr || qn != nullptr) return 1;
    return _Generic(nullptr, nullptr_t: 0, default: 2);
}
#elif BUSTER_CASE == 12
#include <stddef.h>
int main(void)
{
    nullptr_t np = nullptr;
    int *ip = np;
    int (*fp)(void) = nullptr;
    void *vp = NULL;
    return ip != nullptr || fp != nullptr || vp != nullptr;
}
#elif BUSTER_CASE == 13
#include <stddef.h>
int main(void)
{
    nullptr_t np = nullptr;
    int *ip = np, *zp = NULL;
    void *vp = NULL;
    if (ip != nullptr || nullptr != ip) return 1;
    return vp != nullptr || ip != zp || zp != nullptr;
}
#elif BUSTER_CASE == 14
#include <stddef.h>
int main(void)
{
    nullptr_t np = nullptr;
    void *vp = NULL;
    if ((_Bool)nullptr || (_Bool)np || (_Bool)vp) return 1;
    if ((_Bool)NULL) return 2;
    return 0;
}
#elif BUSTER_CASE == 15
#include <stddef.h>
int main(void)
{
    typedef typeof(nullptr) nt;
    nt np = nullptr;
    void *vp = NULL;
    if (!_Generic(np, nullptr_t: 1, default: 0)) return 1;
    return vp != nullptr;
}
#elif BUSTER_CASE == 16
#include <stddef.h>
int main(void)
{
    typeof(nullptr) np = nullptr;
    nullptr_t *tp = &np;
    void *vp = NULL;
    if (!_Generic(np, nullptr_t: 1, default: 0)) return 1;
    return !_Generic(tp, nullptr_t *: 1, default: 0) || vp != nullptr;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
