// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Musl run-set probe: links three musl objects built by the compiler under test and prints their results.
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

extern int strverscmp(const char*, const char*);
extern char* __crypt_sha256(const char*, const char*, char*);
extern void* bsearch(const void*, const void*, size_t, size_t, int (*)(const void*, const void*));

static int cmp_i(const void* a, const void* b)
{
    int x = *(const int*)a;
    int y = *(const int*)b;
    return (x > y) - (x < y);
}

int main(void)
{
    char out[256];
    const char* h = __crypt_sha256("wavefront-zen5", "$5$rounds=1000$saltsalt", out);
    int arr[8] = { 3, 7, 11, 19, 23, 31, 41, 59 };
    int key = 31;
    int* f = (int*)bsearch(&key, arr, 8, sizeof(int), cmp_i);
    printf("%s|%d|%d|%d\n", h ? h : "NULL", strverscmp("v1.10", "v1.2") > 0, strverscmp("a09", "a10") < 0, f ? *f : -1);
    return 0;
}
