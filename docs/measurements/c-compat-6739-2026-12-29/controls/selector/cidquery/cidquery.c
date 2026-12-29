// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Clang 23 __is_identifier keyword-query controls (#6800), Linux x86-64 LP64.
// Build one case with -DBUSTER_CASE=1..16 under C17/GNU17/C23/GNU23; each case is
// valid in all four modes and exits 0 iff its keyword and query behavior holds.
#if BUSTER_CASE == 1
int main(void)
{
    int plain = 7;
    _Bool flag = plain == 7;
#if __is_identifier(plain) != 1 || __is_identifier(int) != 0 || __is_identifier(_Bool) != 0
    return 1;
#endif
    return flag ? 0 : 1;
}
#elif BUSTER_CASE == 2
#define BUSTER_WORD int
int main(void)
{
#if __is_identifier(BUSTER_WORD) != 1
    return 1;
#endif
    BUSTER_WORD value = 3;
    return value != 3;
}
#elif BUSTER_CASE == 3
#define BUSTER_KW int
#define BUSTER_IS_ID(x) __is_identifier(x)
int main(void)
{
#if BUSTER_IS_ID(BUSTER_KW) != 0 || BUSTER_IS_ID(plain) != 1
    return 1;
#endif
    BUSTER_KW plain = 0;
    return plain;
}
#elif BUSTER_CASE == 4
int main(void)
{
#if (__STDC_VERSION__ < 202311L) != (__is_identifier(bool) != 0)
    return 1;
#endif
#if __STDC_VERSION__ >= 202311L
    return _Generic((bool)1, _Bool: 0, default: 1);
#else
    int bool = 1;
    return bool - 1;
#endif
}
#elif BUSTER_CASE == 5
int main(void)
{
#if (__STDC_VERSION__ < 202311L) != (__is_identifier(true) != 0) || __is_identifier(true) != __is_identifier(false)
    return 1;
#endif
#if __STDC_VERSION__ >= 202311L
    return !(true && !false);
#else
    int true = 1, false = 0;
    return !(true && !false);
#endif
}
#elif BUSTER_CASE == 6
int main(void)
{
#if (__STDC_VERSION__ < 202311L) != (__is_identifier(static_assert) != 0) || __is_identifier(_Static_assert) != 0
    return 1;
#endif
#if __STDC_VERSION__ >= 202311L
    static_assert(1, "C23 static_assert");
    return 0;
#else
    _Static_assert(1, "C17 _Static_assert");
    int static_assert = 0;
    return static_assert;
#endif
}
#elif BUSTER_CASE == 7
int main(void)
{
#if (__STDC_VERSION__ < 202311L) != (__is_identifier(alignas) != 0) || __is_identifier(_Alignas) != 0
    return 1;
#endif
#if __STDC_VERSION__ >= 202311L
    alignas(16) int x = 1;
    return x != 1 || ((unsigned long)&x & 15ul) != 0;
#else
    _Alignas(16) int x = 1;
    int alignas = 0;
    return alignas || x != 1 || ((unsigned long)&x & 15ul) != 0;
#endif
}
#elif BUSTER_CASE == 8
int main(void)
{
#if (__STDC_VERSION__ < 202311L) != (__is_identifier(alignof) != 0) || \
    __is_identifier(_Alignof) != 0 || __is_identifier(__alignof__) != 0
    return 1;
#endif
#if __STDC_VERSION__ >= 202311L
    return alignof(int) != _Alignof(int) || __alignof__(int) != _Alignof(int);
#else
    int alignof = 0;
    return alignof || __alignof__(int) != _Alignof(int);
#endif
}
#elif BUSTER_CASE == 9
int main(void)
{
#if (__STDC_VERSION__ < 202311L) != (__is_identifier(thread_local) != 0) || \
    __is_identifier(_Thread_local) != 0
    return 1;
#endif
#if __STDC_VERSION__ >= 202311L
    static thread_local int v = 3;
    return v != 3;
#else
    static _Thread_local int v = 3;
    int thread_local = 0;
    return thread_local || v != 3;
#endif
}
#elif BUSTER_CASE == 10
int main(void)
{
#if (__STDC_VERSION__ < 202311L) != (__is_identifier(nullptr) != 0)
    return 1;
#endif
#if __STDC_VERSION__ >= 202311L
    void *p = nullptr;
    return p != nullptr;
#else
    int nullptr = 0;
    return nullptr != 0;
#endif
}
#elif BUSTER_CASE == 11
int main(void)
{
#if (__STDC_VERSION__ < 202311L) != (__is_identifier(constexpr) != 0)
    return 1;
#endif
#if __STDC_VERSION__ >= 202311L
    constexpr int n = 5;
    return n != 5;
#else
    int constexpr = 0;
    return constexpr;
#endif
}
#elif BUSTER_CASE == 12
int main(void)
{
#if ((__STDC_VERSION__ < 202311L) && defined(__STRICT_ANSI__)) != (__is_identifier(typeof) != 0) || \
    __is_identifier(__typeof__) != 0 || __is_identifier(__typeof) != 0
    return 1;
#endif
#if __STDC_VERSION__ >= 202311L || !defined(__STRICT_ANSI__)
    const int c = 4;
    typeof(c) v = c;
    __typeof__(int) w = 2;
    return _Generic(&v, const int *: (v != 4 || w != 2), default: 1);
#else
    int typeof = 0;
    __typeof__(int) w = 2;
    return typeof || w != 2;
#endif
}
#elif BUSTER_CASE == 13
int main(void)
{
#if (__STDC_VERSION__ < 202311L) != (__is_identifier(typeof_unqual) != 0)
    return 1;
#endif
#if __STDC_VERSION__ >= 202311L
    const int c = 6;
    typeof_unqual(c) v = c;
    v = 7;
    return _Generic(&v, int *: v - 7, default: 1);
#else
    int typeof_unqual = 0;
    return typeof_unqual;
#endif
}
#elif BUSTER_CASE == 14
int main(void)
{
#if defined(__STRICT_ANSI__) != (__is_identifier(asm) != 0) || __is_identifier(__asm__) != 0
    return 1;
#endif
#if defined(__STRICT_ANSI__)
    int asm = 0;
    __asm__("" ::: "memory");
    return asm;
#else
    asm("" ::: "memory");
    return 0;
#endif
}
#elif BUSTER_CASE == 15
static __inline__ __signed__ int f(__const__ __volatile__ int *__restrict__ p)
{
    return *p;
}
int main(void)
{
#if __is_identifier(__const__) != 0 || __is_identifier(__inline__) != 0 || \
    __is_identifier(__restrict__) != 0 || __is_identifier(__signed__) != 0 || \
    __is_identifier(__volatile__) != 0
    return 1;
#endif
    int x = 4;
    return f(&x) != 4;
}
#elif BUSTER_CASE == 16
static int bump(int *restrict p)
{
    return ++*p;
}
int main(void)
{
#if __is_identifier(_Atomic) != 0 || __is_identifier(_Generic) != 0 || __is_identifier(restrict) != 0
    return 1;
#endif
    int x = 3;
    _Atomic int a = x;
    ++a;
    return bump(&x) != 4 || a != 4 || _Generic(x, int: 0, default: 1);
}
#else
#error "define BUSTER_CASE to an integer from 1 to 16"
#endif
