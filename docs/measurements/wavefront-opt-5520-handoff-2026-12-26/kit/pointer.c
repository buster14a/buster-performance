// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// System V AMD64 pointer constants and comparisons. Integer-derived pointers are never dereferenced.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
extern int absent(void) __attribute__((weak));
static int present(void)
{
    return 17;
}
static void* volatile retained;
static void* storage[5];
static volatile unsigned trace;
#define NI __attribute__((noinline))
NI int predicate(void* p, void* q)
{
    if (p != NULL)
    {
        trace = trace * 5u + 1u;
    }
    if (NULL == p)
    {
        trace = trace * 5u + 2u;
    }
    if (!p)
    {
        trace = trace * 5u + 3u;
    }
    if (q == 0 && p != 0)
    {
        trace = trace * 5u + 4u;
    }
    return (p == q) | (p == (void*)-1L) << 1 | (p != (void*)(uintptr_t)UINT32_MAX) << 2 |
           ((void*)0x80000000u == p) << 3 | (p == (void*)(uintptr_t)0x1234567887654321ull) << 4;
}
static inline __attribute__((always_inline)) uintptr_t argument(void* p, void* q)
{
    return (p == NULL ? (uintptr_t)q : (uintptr_t)p) ^ (uintptr_t)(p != NULL && q == NULL);
}
NI static void* factory(int n)
{
    if (n == 0) return NULL;
    if (n == 1) return (void*)(uintptr_t)UINT32_MAX;
    if (n == 2) return (void*)-1L;
    if (n == 3) return (void*)0x80000000u;
    return (void*)(uintptr_t)0x1234567887654321ull;
}
NI int functions(int (*f)(void))
{
    if (f == 0)
    {
        return absent ? 2 : 3;
    }
    return f() + (present != NULL);
}
int main(void)
{
    int marker;
    void* in[7];
    for (int i = 0; i < 5; ++i)
    {
        in[i] = factory(i);
        storage[i] = in[i];
    }
    in[5] = &marker;
    in[6] = &in;
    printf("%d %d %d\n", functions(present), functions(NULL), functions(absent));
    for (int i = 0; i < 7; ++i)
    {
        retained = in[i];
        for (int j = 0; j < 7; ++j)
        {
            void* p = retained;
            int n = predicate(p, in[j]);
            printf("%d %u %d %d\n", n, trace, argument(NULL,p) == (uintptr_t)p, argument(p,NULL) == ((uintptr_t)p ^ (uintptr_t)(p != 0)));
        }
        retained = NULL;
        printf("%d %d\n", retained == 0, retained == (void*)-1L);
    }
    for (int i = 0; i < 5; ++i)
    {
        printf("%llx\n", (unsigned long long)(uintptr_t)storage[i]);
        storage[i] = NULL;
        printf("%d\n", storage[i] == 0);
    }
}
