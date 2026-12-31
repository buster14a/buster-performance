// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C17 <stdatomic.h> controls for simple int and unsigned objects (#5565).
// Compile one case at a time with -DBUSTER_CASE=1..16; 0 means the case passed.
#include <stdatomic.h>

#if BUSTER_CASE == 1
int main(void)
{
    atomic_uint x;
    atomic_init(&x, 40u);
    unsigned int a = atomic_load(&x);
    unsigned int b = atomic_load_explicit(&x, memory_order_relaxed);
    _Static_assert(_Generic(atomic_load(&x), unsigned int: 1, default: 0), "atomic_load type");
    return a == 40u && b == 40u ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    atomic_int x;
    atomic_init(&x, -7);
    int y = atomic_load_explicit(&x, memory_order_seq_cst);
    _Static_assert(_Generic(atomic_load(&x), int: 1, default: 0), "atomic_load type");
    return y == -7 ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    atomic_uint x;
    atomic_init(&x, 1u);
    atomic_store(&x, 0xCAFEBABEu);
    unsigned int y = atomic_load(&x);
    atomic_store(&x, 0x12345678u);
    return y == 0xCAFEBABEu && atomic_load(&x) == 0x12345678u ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    atomic_uint x;
    atomic_init(&x, 0u);
    atomic_store_explicit(&x, 0xDEADBEEFu, memory_order_release);
    unsigned int y = atomic_load_explicit(&x, memory_order_acquire);
    return y == 0xDEADBEEFu ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    atomic_int x;
    atomic_init(&x, 3);
    atomic_store_explicit(&x, -12345, memory_order_relaxed);
    int y = atomic_load_explicit(&x, memory_order_relaxed);
    return y == -12345 ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    atomic_uint x;
    atomic_init(&x, 0x12345678u);
    unsigned int old = atomic_exchange(&x, 0xA5A5A5A5u);
    unsigned int now = atomic_load(&x);
    return old == 0x12345678u && now == 0xA5A5A5A5u ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    atomic_int x;
    atomic_init(&x, -2);
    int old = atomic_exchange_explicit(&x, 17, memory_order_acq_rel);
    int now = atomic_load_explicit(&x, memory_order_relaxed);
    return old == -2 && now == 17 ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    atomic_uint x;
    atomic_init(&x, 0xF0u);
    unsigned int old = atomic_fetch_xor(&x, 0x3Cu);
    unsigned int now = atomic_load(&x);
    return old == 0xF0u && now == 0xCCu ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    atomic_int x;
    atomic_init(&x, 0x1234);
    int old = atomic_fetch_xor_explicit(&x, 0x00FF, memory_order_relaxed);
    int now = atomic_load_explicit(&x, memory_order_relaxed);
    return old == 0x1234 && now == 0x12CB ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    atomic_uint x;
    atomic_init(&x, 0x00FFu);
    unsigned int old = atomic_fetch_and(&x, 0x0F0Fu);
    unsigned int now = atomic_load(&x);
    return old == 0x00FFu && now == 0x000Fu ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    atomic_int x;
    atomic_init(&x, 0x7F3C);
    int old = atomic_fetch_and_explicit(&x, 0x0FF0, memory_order_acquire);
    int now = atomic_load_explicit(&x, memory_order_acquire);
    return old == 0x7F3C && now == 0x0F30 ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    atomic_uint x;
    atomic_init(&x, 0x000Fu);
    unsigned int old = atomic_fetch_or(&x, 0x00F0u);
    unsigned int now = atomic_load(&x);
    return old == 0x000Fu && now == 0x00FFu ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    atomic_int x;
    atomic_init(&x, 0x1200);
    int old = atomic_fetch_or_explicit(&x, 0x0034, memory_order_acq_rel);
    int now = atomic_load_explicit(&x, memory_order_relaxed);
    return old == 0x1200 && now == 0x1234 ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    atomic_uint x;
    unsigned int expected = 5u;
    atomic_init(&x, 5u);
    _Bool ok = atomic_compare_exchange_strong(&x, &expected, 9u);
    return ok && expected == 5u && atomic_load(&x) == 9u ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    atomic_int x;
    int expected = 12;
    atomic_init(&x, -7);
    _Bool ok = atomic_compare_exchange_strong(&x, &expected, 42);
    return !ok && expected == -7 && atomic_load(&x) == -7 ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    atomic_uint x;
    atomic_init(&x, 5u);
    unsigned int expected = 5u, other = 7u;
    _Bool ok = atomic_compare_exchange_strong_explicit(&x, &expected, 9u, memory_order_acq_rel, memory_order_acquire);
    _Bool no = atomic_compare_exchange_strong_explicit(&x, &other, 11u, memory_order_acq_rel, memory_order_acquire);
    return ok && !no && expected == 5u && other == 9u && atomic_load(&x) == 9u ? 0 : 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
