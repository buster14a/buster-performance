#include <stdatomic.h>
#include <stddef.h>
#if BUSTER_CASE == 1
#include <stdint.h>
#include <uchar.h>
#endif

#ifndef BUSTER_CASE
#error "BUSTER_CASE must select a case"
#endif

#if BUSTER_CASE == 1
int main(void)
{
    int failed = 0;
    atomic_bool a_bool;
    atomic_char a_char;
    atomic_schar a_schar;
    atomic_uchar a_uchar;
    atomic_short a_short;
    atomic_ushort a_ushort;
    atomic_int a_int;
    atomic_uint a_uint;
    atomic_long a_long;
    atomic_ulong a_ulong;
    atomic_llong a_llong;
    atomic_ullong a_ullong;
    atomic_char16_t a_char16;
    atomic_char32_t a_char32;
    atomic_wchar_t a_wchar;
    atomic_int_least8_t a_int_least8;
    atomic_uint_least8_t a_uint_least8;
    atomic_int_least16_t a_int_least16;
    atomic_uint_least16_t a_uint_least16;
    atomic_int_least32_t a_int_least32;
    atomic_uint_least32_t a_uint_least32;
    atomic_int_least64_t a_int_least64;
    atomic_uint_least64_t a_uint_least64;
    atomic_int_fast8_t a_int_fast8;
    atomic_uint_fast8_t a_uint_fast8;
    atomic_int_fast16_t a_int_fast16;
    atomic_uint_fast16_t a_uint_fast16;
    atomic_int_fast32_t a_int_fast32;
    atomic_uint_fast32_t a_uint_fast32;
    atomic_int_fast64_t a_int_fast64;
    atomic_uint_fast64_t a_uint_fast64;
    atomic_intptr_t a_intptr;
    atomic_uintptr_t a_uintptr;
    atomic_size_t a_size;
    atomic_ptrdiff_t a_ptrdiff;
    atomic_intmax_t a_intmax;
    atomic_uintmax_t a_uintmax;

    atomic_init(&a_bool, 1);
    atomic_init(&a_char, 3);
    atomic_init(&a_schar, 3);
    atomic_init(&a_uchar, 3);
    atomic_init(&a_short, 3);
    atomic_init(&a_ushort, 3);
    atomic_init(&a_int, 3);
    atomic_init(&a_uint, 3u);
    atomic_init(&a_long, 3);
    atomic_init(&a_ulong, 3ul);
    atomic_init(&a_llong, 3);
    atomic_init(&a_ullong, 3ull);
    atomic_init(&a_char16, 3);
    atomic_init(&a_char32, 3);
    atomic_init(&a_wchar, 3);
    atomic_init(&a_int_least8, 3);
    atomic_init(&a_uint_least8, 3);
    atomic_init(&a_int_least16, 3);
    atomic_init(&a_uint_least16, 3);
    atomic_init(&a_int_least32, 3);
    atomic_init(&a_uint_least32, 3);
    atomic_init(&a_int_least64, 3);
    atomic_init(&a_uint_least64, 3);
    atomic_init(&a_int_fast8, 3);
    atomic_init(&a_uint_fast8, 3);
    atomic_init(&a_int_fast16, 3);
    atomic_init(&a_uint_fast16, 3);
    atomic_init(&a_int_fast32, 3);
    atomic_init(&a_uint_fast32, 3);
    atomic_init(&a_int_fast64, 3);
    atomic_init(&a_uint_fast64, 3);
    atomic_init(&a_intptr, 3);
    atomic_init(&a_uintptr, 3);
    atomic_init(&a_size, 3);
    atomic_init(&a_ptrdiff, 3);
    atomic_init(&a_intmax, 3);
    atomic_init(&a_uintmax, 3);

    if (!_Generic(atomic_load(&a_bool), _Bool: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_char), char: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_schar), signed char: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_uchar), unsigned char: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_short), short: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_ushort), unsigned short: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_int), int: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_uint), unsigned int: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_long), long: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_ulong), unsigned long: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_llong), long long: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_ullong), unsigned long long: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_char16), char16_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_char32), char32_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_wchar), wchar_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_int_least8), int_least8_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_uint_least8), uint_least8_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_int_least16), int_least16_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_uint_least16), uint_least16_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_int_least32), int_least32_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_uint_least32), uint_least32_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_int_least64), int_least64_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_uint_least64), uint_least64_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_int_fast8), int_fast8_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_uint_fast8), uint_fast8_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_int_fast16), int_fast16_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_uint_fast16), uint_fast16_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_int_fast32), int_fast32_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_uint_fast32), uint_fast32_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_int_fast64), int_fast64_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_uint_fast64), uint_fast64_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_intptr), intptr_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_uintptr), uintptr_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_size), size_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_ptrdiff), ptrdiff_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_intmax), intmax_t: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&a_uintmax), uintmax_t: 1, default: 0))
    {
        failed = 1;
    }

    if (atomic_load(&a_bool) != 1)
    {
        failed = 1;
    }
    if (atomic_load(&a_char) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_schar) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_uchar) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_short) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_ushort) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_int) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_uint) != 3u)
    {
        failed = 1;
    }
    if (atomic_load(&a_long) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_ulong) != 3ul)
    {
        failed = 1;
    }
    if (atomic_load(&a_llong) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_ullong) != 3ull)
    {
        failed = 1;
    }
    if (atomic_load(&a_char16) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_char32) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_wchar) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_int_least8) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_uint_least8) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_int_least16) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_uint_least16) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_int_least32) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_uint_least32) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_int_least64) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_uint_least64) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_int_fast8) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_uint_fast8) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_int_fast16) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_uint_fast16) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_int_fast32) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_uint_fast32) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_int_fast64) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_uint_fast64) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_intptr) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_uintptr) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_size) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_ptrdiff) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_intmax) != 3)
    {
        failed = 1;
    }
    if (atomic_load(&a_uintmax) != 3)
    {
        failed = 1;
    }

    return failed;
}
#elif BUSTER_CASE == 2
int main(void)
{
    int failed = 0;
    memory_order orders[6];

    orders[0] = memory_order_relaxed;
    orders[1] = memory_order_consume;
    orders[2] = memory_order_acquire;
    orders[3] = memory_order_release;
    orders[4] = memory_order_acq_rel;
    orders[5] = memory_order_seq_cst;
    if (!_Generic(orders[0], memory_order: 1, default: 0))
    {
        failed = 1;
    }
    for (int i = 0; i < 6; ++i)
    {
        for (int j = i + 1; j < 6; ++j)
        {
            if (orders[i] == orders[j])
            {
                failed = 1;
            }
        }
    }
    return failed;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int failed = 0;
    static const int lock_free[] = {
        ATOMIC_BOOL_LOCK_FREE,
        ATOMIC_CHAR_LOCK_FREE,
        ATOMIC_CHAR16_T_LOCK_FREE,
        ATOMIC_CHAR32_T_LOCK_FREE,
        ATOMIC_WCHAR_T_LOCK_FREE,
        ATOMIC_SHORT_LOCK_FREE,
        ATOMIC_INT_LOCK_FREE,
        ATOMIC_LONG_LOCK_FREE,
        ATOMIC_LLONG_LOCK_FREE,
        ATOMIC_POINTER_LOCK_FREE
    };

    for (size_t i = 0; i < sizeof(lock_free) / sizeof(lock_free[0]); ++i)
    {
        if (lock_free[i] < 0 || lock_free[i] > 2)
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int failed = 0;
    static atomic_int static_value = ATOMIC_VAR_INIT(19);
    atomic_int automatic_value = ATOMIC_VAR_INIT(23);
    atomic_bool boolean_value = ATOMIC_VAR_INIT(1);

    if (!_Generic(atomic_load(&static_value), int: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&automatic_value), int: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&boolean_value), _Bool: 1, default: 0))
    {
        failed = 1;
    }
    if (atomic_load(&static_value) != 19)
    {
        failed = 1;
    }
    if (atomic_load(&automatic_value) != 23)
    {
        failed = 1;
    }
    if (atomic_load(&boolean_value) != 1)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 5
int main(void)
{
    int failed = 0;
    atomic_flag flag = ATOMIC_FLAG_INIT;
    atomic_flag second_flag = ATOMIC_FLAG_INIT;

    if (!_Generic(atomic_flag_test_and_set(&flag), _Bool: 1, default: 0))
    {
        failed = 1;
    }
    if (atomic_flag_test_and_set(&flag) != 0)
    {
        failed = 1;
    }
    if (atomic_flag_test_and_set(&flag) != 1)
    {
        failed = 1;
    }
    atomic_flag_clear(&flag);
    if (atomic_flag_test_and_set(&flag) != 0)
    {
        failed = 1;
    }
    if (atomic_flag_test_and_set(&second_flag) != 0)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 6
int main(void)
{
    int failed = 0;
    _Atomic int direct;
    atomic_uint unsigned_value;
    atomic_bool boolean_value;

    atomic_init(&direct, -17);
    atomic_init(&unsigned_value, 123u);
    atomic_init(&boolean_value, 1);
    if (!_Generic(atomic_load(&direct), int: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&unsigned_value), unsigned int: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&boolean_value), _Bool: 1, default: 0))
    {
        failed = 1;
    }
    if (atomic_load(&direct) != -17)
    {
        failed = 1;
    }
    if (atomic_load(&unsigned_value) != 123u)
    {
        failed = 1;
    }
    if (atomic_load(&boolean_value) != 1)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 7
int main(void)
{
    int failed = 0;
    atomic_int value;
    _Bool lock_free;

    atomic_init(&value, 11);
    if (!_Generic(atomic_is_lock_free(&value), _Bool: 1, default: 0))
    {
        failed = 1;
    }
    lock_free = atomic_is_lock_free(&value);
    if (lock_free != 1)
    {
        failed = 1;
    }
    if (atomic_load(&value) != 11)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 8
int main(void)
{
    int failed = 0;
    atomic_int value;

    atomic_init(&value, 1);
    atomic_store(&value, 42);
    if (atomic_load(&value) != 42)
    {
        failed = 1;
    }
    if (!_Generic(atomic_load(&value), int: 1, default: 0))
    {
        failed = 1;
    }
    atomic_store(&value, -7);
    if (atomic_load_explicit(&value, memory_order_relaxed) != -7)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 9
int main(void)
{
    int failed = 0;
    atomic_int value;
    memory_order orders[3];
    int values[3];

    atomic_init(&value, 0);
    orders[0] = memory_order_relaxed;
    orders[1] = memory_order_release;
    orders[2] = memory_order_seq_cst;
    values[0] = 10;
    values[1] = 20;
    values[2] = 30;
    for (int i = 0; i < 3; ++i)
    {
        atomic_store_explicit(&value, values[i], orders[i]);
        if (!_Generic(atomic_load(&value), int: 1, default: 0))
        {
            failed = 1;
        }
        if (atomic_load_explicit(&value, memory_order_relaxed) != values[i])
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 10
int main(void)
{
    int failed = 0;
    atomic_int value;

    atomic_init(&value, 73);
    if (!_Generic(atomic_load(&value), int: 1, default: 0))
    {
        failed = 1;
    }
    if (atomic_load(&value) != 73)
    {
        failed = 1;
    }
    if (atomic_load(&value) != 73)
    {
        failed = 1;
    }
    atomic_store(&value, -9);
    if (atomic_load(&value) != -9)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 11
int main(void)
{
    int failed = 0;
    atomic_int value;
    memory_order orders[4];
    int values[4];

    atomic_init(&value, 0);
    orders[0] = memory_order_relaxed;
    orders[1] = memory_order_consume;
    orders[2] = memory_order_acquire;
    orders[3] = memory_order_seq_cst;
    values[0] = 11;
    values[1] = 22;
    values[2] = 33;
    values[3] = 44;
    if (!_Generic(atomic_load_explicit(&value, memory_order_relaxed), int: 1, default: 0))
    {
        failed = 1;
    }
    for (int i = 0; i < 4; ++i)
    {
        atomic_store_explicit(&value, values[i], memory_order_relaxed);
        if (atomic_load_explicit(&value, orders[i]) != values[i])
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 12
int main(void)
{
    int failed = 0;
    atomic_int value;
    int previous;

    atomic_init(&value, 12);
    if (!_Generic(atomic_exchange(&value, 0), int: 1, default: 0))
    {
        failed = 1;
    }
    previous = atomic_exchange(&value, 34);
    if (previous != 12)
    {
        failed = 1;
    }
    if (atomic_load(&value) != 34)
    {
        failed = 1;
    }
    previous = atomic_exchange(&value, -5);
    if (previous != 34 || atomic_load(&value) != -5)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int failed = 0;
    atomic_int value;
    memory_order orders[5];
    int previous_values[5];
    int desired_values[5];
    int previous;

    atomic_init(&value, 0);
    orders[0] = memory_order_relaxed;
    orders[1] = memory_order_acquire;
    orders[2] = memory_order_release;
    orders[3] = memory_order_acq_rel;
    orders[4] = memory_order_seq_cst;
    previous_values[0] = 10;
    previous_values[1] = 20;
    previous_values[2] = 30;
    previous_values[3] = 40;
    previous_values[4] = 50;
    desired_values[0] = -1;
    desired_values[1] = -2;
    desired_values[2] = -3;
    desired_values[3] = -4;
    desired_values[4] = -5;
    if (!_Generic(atomic_exchange_explicit(&value, 0, memory_order_relaxed), int: 1, default: 0))
    {
        failed = 1;
    }
    for (int i = 0; i < 5; ++i)
    {
        atomic_store_explicit(&value, previous_values[i], memory_order_relaxed);
        previous = atomic_exchange_explicit(&value, desired_values[i], orders[i]);
        if (previous != previous_values[i])
        {
            failed = 1;
        }
        if (atomic_load_explicit(&value, memory_order_relaxed) != desired_values[i])
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 14
int main(void)
{
    int failed = 0;
    atomic_int value;
    int expected;
    _Bool exchanged;

    atomic_init(&value, 5);
    expected = 5;
    if (!_Generic(atomic_compare_exchange_strong(&value, &expected, 1), _Bool: 1, default: 0))
    {
        failed = 1;
    }
    exchanged = atomic_compare_exchange_strong(&value, &expected, 9);
    if (exchanged != 1 || expected != 5 || atomic_load(&value) != 9)
    {
        failed = 1;
    }
    atomic_store(&value, 12);
    expected = 5;
    exchanged = atomic_compare_exchange_strong(&value, &expected, 20);
    if (exchanged != 0 || expected != 12 || atomic_load(&value) != 12)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 15
int main(void)
{
    struct order_pair
    {
        memory_order success;
        memory_order failure;
    };
    int failed = 0;
    atomic_int value;
    int expected;
    _Bool exchanged;
    const struct order_pair pairs[] = {
        { memory_order_relaxed, memory_order_relaxed },
        { memory_order_acquire, memory_order_relaxed },
        { memory_order_acquire, memory_order_acquire },
        { memory_order_release, memory_order_relaxed },
        { memory_order_acq_rel, memory_order_relaxed },
        { memory_order_acq_rel, memory_order_acquire },
        { memory_order_seq_cst, memory_order_relaxed },
        { memory_order_seq_cst, memory_order_acquire },
        { memory_order_seq_cst, memory_order_seq_cst }
    };

    atomic_init(&value, 5);
    expected = 5;
    if (!_Generic(atomic_compare_exchange_strong_explicit(&value, &expected, 1, memory_order_seq_cst, memory_order_seq_cst), _Bool: 1, default: 0))
    {
        failed = 1;
    }
    for (size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); ++i)
    {
        atomic_store_explicit(&value, 5, memory_order_relaxed);
        expected = 5;
        exchanged = atomic_compare_exchange_strong_explicit(&value, &expected, 9, pairs[i].success, pairs[i].failure);
        if (exchanged != 1 || expected != 5 || atomic_load_explicit(&value, memory_order_relaxed) != 9)
        {
            failed = 1;
        }
        atomic_store_explicit(&value, 12, memory_order_relaxed);
        expected = 5;
        exchanged = atomic_compare_exchange_strong_explicit(&value, &expected, 20, pairs[i].success, pairs[i].failure);
        if (exchanged != 0 || expected != 12 || atomic_load_explicit(&value, memory_order_relaxed) != 12)
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 16
int main(void)
{
    int failed = 0;
    atomic_int value;
    int expected;
    _Bool exchanged;

    atomic_init(&value, 5);
    expected = 5;
    if (!_Generic(atomic_compare_exchange_weak(&value, &expected, 1), _Bool: 1, default: 0))
    {
        failed = 1;
    }
    exchanged = atomic_compare_exchange_weak(&value, &expected, 9);
    if (exchanged == 1)
    {
        if (expected != 5 || atomic_load(&value) != 9)
        {
            failed = 1;
        }
    }
    else if (exchanged == 0)
    {
        if (expected != 5 || atomic_load(&value) != 5)
        {
            failed = 1;
        }
    }
    else
    {
        failed = 1;
    }
    atomic_store(&value, 12);
    expected = 5;
    exchanged = atomic_compare_exchange_weak(&value, &expected, 20);
    if (exchanged != 0 || expected != 12 || atomic_load(&value) != 12)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 17
int main(void)
{
    struct order_pair
    {
        memory_order success;
        memory_order failure;
    };
    int failed = 0;
    atomic_int value;
    int expected;
    _Bool exchanged;
    const struct order_pair pairs[] = {
        { memory_order_relaxed, memory_order_relaxed },
        { memory_order_acquire, memory_order_relaxed },
        { memory_order_acquire, memory_order_acquire },
        { memory_order_release, memory_order_relaxed },
        { memory_order_acq_rel, memory_order_relaxed },
        { memory_order_acq_rel, memory_order_acquire },
        { memory_order_seq_cst, memory_order_relaxed },
        { memory_order_seq_cst, memory_order_acquire },
        { memory_order_seq_cst, memory_order_seq_cst }
    };

    atomic_init(&value, 5);
    expected = 5;
    if (!_Generic(atomic_compare_exchange_weak_explicit(&value, &expected, 1, memory_order_seq_cst, memory_order_seq_cst), _Bool: 1, default: 0))
    {
        failed = 1;
    }
    for (size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); ++i)
    {
        atomic_store_explicit(&value, 5, memory_order_relaxed);
        expected = 5;
        exchanged = atomic_compare_exchange_weak_explicit(&value, &expected, 9, pairs[i].success, pairs[i].failure);
        if (exchanged == 1)
        {
            if (expected != 5 || atomic_load_explicit(&value, memory_order_relaxed) != 9)
            {
                failed = 1;
            }
        }
        else if (exchanged == 0)
        {
            if (expected != 5 || atomic_load_explicit(&value, memory_order_relaxed) != 5)
            {
                failed = 1;
            }
        }
        else
        {
            failed = 1;
        }
        atomic_store_explicit(&value, 12, memory_order_relaxed);
        expected = 5;
        exchanged = atomic_compare_exchange_weak_explicit(&value, &expected, 20, pairs[i].success, pairs[i].failure);
        if (exchanged != 0 || expected != 12 || atomic_load_explicit(&value, memory_order_relaxed) != 12)
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 18
int main(void)
{
    int failed = 0;
    atomic_int value;
    _Atomic(int *) pointer_value;
    int storage[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
    int previous;
    int *previous_pointer;

    atomic_init(&value, 7);
    atomic_init(&pointer_value, &storage[1]);
    if (!_Generic(atomic_fetch_add(&value, 1), int: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_fetch_add(&pointer_value, 1), int *: 1, default: 0))
    {
        failed = 1;
    }
    previous = atomic_fetch_add(&value, 5);
    if (previous != 7)
    {
        failed = 1;
    }
    if (atomic_load(&value) != 12)
    {
        failed = 1;
    }
    previous_pointer = atomic_fetch_add(&pointer_value, 2);
    if (previous_pointer != &storage[1])
    {
        failed = 1;
    }
    if (atomic_load(&pointer_value) != &storage[3])
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 19
int main(void)
{
    int failed = 0;
    atomic_int value;
    _Atomic(int *) pointer_value;
    int storage[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
    memory_order orders[5];
    int starts[5];
    int previous;
    int *previous_pointer;

    atomic_init(&value, 0);
    atomic_init(&pointer_value, &storage[0]);
    orders[0] = memory_order_relaxed;
    orders[1] = memory_order_acquire;
    orders[2] = memory_order_release;
    orders[3] = memory_order_acq_rel;
    orders[4] = memory_order_seq_cst;
    starts[0] = 10;
    starts[1] = 20;
    starts[2] = 30;
    starts[3] = 40;
    starts[4] = 50;
    if (!_Generic(atomic_fetch_add_explicit(&value, 1, memory_order_relaxed), int: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_fetch_add_explicit(&pointer_value, 1, memory_order_relaxed), int *: 1, default: 0))
    {
        failed = 1;
    }
    for (int i = 0; i < 5; ++i)
    {
        atomic_store_explicit(&value, starts[i], memory_order_relaxed);
        previous = atomic_fetch_add_explicit(&value, 3, orders[i]);
        if (previous != starts[i] || atomic_load_explicit(&value, memory_order_relaxed) != starts[i] + 3)
        {
            failed = 1;
        }
        atomic_store_explicit(&pointer_value, &storage[i], memory_order_relaxed);
        previous_pointer = atomic_fetch_add_explicit(&pointer_value, 2, orders[i]);
        if (previous_pointer != &storage[i] || atomic_load_explicit(&pointer_value, memory_order_relaxed) != &storage[i + 2])
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 20
int main(void)
{
    int failed = 0;
    atomic_int value;
    _Atomic(int *) pointer_value;
    int storage[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
    int previous;
    int *previous_pointer;

    atomic_init(&value, 15);
    atomic_init(&pointer_value, &storage[6]);
    if (!_Generic(atomic_fetch_sub(&value, 1), int: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_fetch_sub(&pointer_value, 1), int *: 1, default: 0))
    {
        failed = 1;
    }
    previous = atomic_fetch_sub(&value, 4);
    if (previous != 15 || atomic_load(&value) != 11)
    {
        failed = 1;
    }
    previous_pointer = atomic_fetch_sub(&pointer_value, 2);
    if (previous_pointer != &storage[6] || atomic_load(&pointer_value) != &storage[4])
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 21
int main(void)
{
    int failed = 0;
    atomic_int value;
    _Atomic(int *) pointer_value;
    int storage[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
    memory_order orders[5];
    int starts[5];
    int previous;
    int *previous_pointer;

    atomic_init(&value, 0);
    atomic_init(&pointer_value, &storage[6]);
    orders[0] = memory_order_relaxed;
    orders[1] = memory_order_acquire;
    orders[2] = memory_order_release;
    orders[3] = memory_order_acq_rel;
    orders[4] = memory_order_seq_cst;
    starts[0] = 20;
    starts[1] = 30;
    starts[2] = 40;
    starts[3] = 50;
    starts[4] = 60;
    if (!_Generic(atomic_fetch_sub_explicit(&value, 1, memory_order_relaxed), int: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(atomic_fetch_sub_explicit(&pointer_value, 1, memory_order_relaxed), int *: 1, default: 0))
    {
        failed = 1;
    }
    for (int i = 0; i < 5; ++i)
    {
        atomic_store_explicit(&value, starts[i], memory_order_relaxed);
        previous = atomic_fetch_sub_explicit(&value, 3, orders[i]);
        if (previous != starts[i] || atomic_load_explicit(&value, memory_order_relaxed) != starts[i] - 3)
        {
            failed = 1;
        }
        atomic_store_explicit(&pointer_value, &storage[6], memory_order_relaxed);
        previous_pointer = atomic_fetch_sub_explicit(&pointer_value, 2, orders[i]);
        if (previous_pointer != &storage[6] || atomic_load_explicit(&pointer_value, memory_order_relaxed) != &storage[4])
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 22
int main(void)
{
    int failed = 0;
    atomic_uint value;
    unsigned int previous;

    atomic_init(&value, 0x0Fu);
    if (!_Generic(atomic_fetch_or(&value, 1u), unsigned int: 1, default: 0))
    {
        failed = 1;
    }
    previous = atomic_fetch_or(&value, 0x30u);
    if (previous != 0x0Fu)
    {
        failed = 1;
    }
    if (atomic_load(&value) != 0x3Fu)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 23
int main(void)
{
    int failed = 0;
    atomic_uint value;
    memory_order orders[5];
    unsigned int starts[5];
    unsigned int previous;

    atomic_init(&value, 0);
    orders[0] = memory_order_relaxed;
    orders[1] = memory_order_acquire;
    orders[2] = memory_order_release;
    orders[3] = memory_order_acq_rel;
    orders[4] = memory_order_seq_cst;
    starts[0] = 0x01u;
    starts[1] = 0x02u;
    starts[2] = 0x04u;
    starts[3] = 0x08u;
    starts[4] = 0x10u;
    if (!_Generic(atomic_fetch_or_explicit(&value, 1u, memory_order_relaxed), unsigned int: 1, default: 0))
    {
        failed = 1;
    }
    for (int i = 0; i < 5; ++i)
    {
        atomic_store_explicit(&value, starts[i], memory_order_relaxed);
        previous = atomic_fetch_or_explicit(&value, 0x20u, orders[i]);
        if (previous != starts[i] || atomic_load_explicit(&value, memory_order_relaxed) != (starts[i] | 0x20u))
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 24
int main(void)
{
    int failed = 0;
    atomic_uint value;
    unsigned int previous;

    atomic_init(&value, 0x3Cu);
    if (!_Generic(atomic_fetch_xor(&value, 1u), unsigned int: 1, default: 0))
    {
        failed = 1;
    }
    previous = atomic_fetch_xor(&value, 0x0Fu);
    if (previous != 0x3Cu)
    {
        failed = 1;
    }
    if (atomic_load(&value) != 0x33u)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 25
int main(void)
{
    int failed = 0;
    atomic_uint value;
    memory_order orders[5];
    unsigned int starts[5];
    unsigned int previous;

    atomic_init(&value, 0);
    orders[0] = memory_order_relaxed;
    orders[1] = memory_order_acquire;
    orders[2] = memory_order_release;
    orders[3] = memory_order_acq_rel;
    orders[4] = memory_order_seq_cst;
    starts[0] = 0x00u;
    starts[1] = 0x05u;
    starts[2] = 0x0Au;
    starts[3] = 0x0Fu;
    starts[4] = 0x15u;
    if (!_Generic(atomic_fetch_xor_explicit(&value, 1u, memory_order_relaxed), unsigned int: 1, default: 0))
    {
        failed = 1;
    }
    for (int i = 0; i < 5; ++i)
    {
        atomic_store_explicit(&value, starts[i], memory_order_relaxed);
        previous = atomic_fetch_xor_explicit(&value, 0x0Fu, orders[i]);
        if (previous != starts[i] || atomic_load_explicit(&value, memory_order_relaxed) != (starts[i] ^ 0x0Fu))
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 26
int main(void)
{
    int failed = 0;
    atomic_uint value;
    unsigned int previous;

    atomic_init(&value, 0x3Fu);
    if (!_Generic(atomic_fetch_and(&value, 1u), unsigned int: 1, default: 0))
    {
        failed = 1;
    }
    previous = atomic_fetch_and(&value, 0x15u);
    if (previous != 0x3Fu)
    {
        failed = 1;
    }
    if (atomic_load(&value) != 0x15u)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 27
int main(void)
{
    int failed = 0;
    atomic_uint value;
    memory_order orders[5];
    unsigned int starts[5];
    unsigned int previous;

    atomic_init(&value, 0);
    orders[0] = memory_order_relaxed;
    orders[1] = memory_order_acquire;
    orders[2] = memory_order_release;
    orders[3] = memory_order_acq_rel;
    orders[4] = memory_order_seq_cst;
    starts[0] = 0x7Fu;
    starts[1] = 0x3Fu;
    starts[2] = 0x2Au;
    starts[3] = 0x55u;
    starts[4] = 0x6Du;
    if (!_Generic(atomic_fetch_and_explicit(&value, 1u, memory_order_relaxed), unsigned int: 1, default: 0))
    {
        failed = 1;
    }
    for (int i = 0; i < 5; ++i)
    {
        atomic_store_explicit(&value, starts[i], memory_order_relaxed);
        previous = atomic_fetch_and_explicit(&value, 0x0Fu, orders[i]);
        if (previous != starts[i] || atomic_load_explicit(&value, memory_order_relaxed) != (starts[i] & 0x0Fu))
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 28
int main(void)
{
    int failed = 0;
    atomic_flag flag = ATOMIC_FLAG_INIT;

    if (!_Generic(atomic_flag_test_and_set(&flag), _Bool: 1, default: 0))
    {
        failed = 1;
    }
    if (atomic_flag_test_and_set(&flag) != 0)
    {
        failed = 1;
    }
    if (atomic_flag_test_and_set(&flag) != 1)
    {
        failed = 1;
    }
    atomic_flag_clear(&flag);
    if (atomic_flag_test_and_set(&flag) != 0)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 29
int main(void)
{
    int failed = 0;
    atomic_flag flag = ATOMIC_FLAG_INIT;
    memory_order orders[5];
    _Bool first;
    _Bool second;

    orders[0] = memory_order_relaxed;
    orders[1] = memory_order_acquire;
    orders[2] = memory_order_release;
    orders[3] = memory_order_acq_rel;
    orders[4] = memory_order_seq_cst;
    if (!_Generic(atomic_flag_test_and_set_explicit(&flag, memory_order_relaxed), _Bool: 1, default: 0))
    {
        failed = 1;
    }
    for (int i = 0; i < 5; ++i)
    {
        atomic_flag_clear_explicit(&flag, memory_order_relaxed);
        first = atomic_flag_test_and_set_explicit(&flag, orders[i]);
        second = atomic_flag_test_and_set_explicit(&flag, orders[i]);
        if (first != 0 || second != 1)
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 30
int main(void)
{
    int failed = 0;
    atomic_flag flag = ATOMIC_FLAG_INIT;

    if (atomic_flag_test_and_set(&flag) != 0)
    {
        failed = 1;
    }
    atomic_flag_clear(&flag);
    if (atomic_flag_test_and_set(&flag) != 0)
    {
        failed = 1;
    }
    atomic_flag_clear(&flag);
    atomic_flag_clear(&flag);
    if (atomic_flag_test_and_set(&flag) != 0)
    {
        failed = 1;
    }
    return failed;
}
#elif BUSTER_CASE == 31
int main(void)
{
    int failed = 0;
    memory_order orders[3];

    orders[0] = memory_order_relaxed;
    orders[1] = memory_order_release;
    orders[2] = memory_order_seq_cst;
    for (int i = 0; i < 3; ++i)
    {
        atomic_flag flag = ATOMIC_FLAG_INIT;
        if (atomic_flag_test_and_set(&flag) != 0)
        {
            failed = 1;
        }
        atomic_flag_clear_explicit(&flag, orders[i]);
        if (atomic_flag_test_and_set(&flag) != 0)
        {
            failed = 1;
        }
    }
    for (int i = 0; i < 3; ++i)
    {
        atomic_flag flag = ATOMIC_FLAG_INIT;
        atomic_flag_clear_explicit(&flag, orders[i]);
        if (atomic_flag_test_and_set(&flag) != 0)
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 32
int main(void)
{
    int failed = 0;
    atomic_int value;
    memory_order orders[5];
    int values[5];

    atomic_init(&value, 0);
    orders[0] = memory_order_relaxed;
    orders[1] = memory_order_acquire;
    orders[2] = memory_order_release;
    orders[3] = memory_order_acq_rel;
    orders[4] = memory_order_seq_cst;
    values[0] = 1;
    values[1] = 2;
    values[2] = 3;
    values[3] = 4;
    values[4] = 5;
    for (int i = 0; i < 5; ++i)
    {
        atomic_thread_fence(orders[i]);
        atomic_store_explicit(&value, values[i], memory_order_relaxed);
        atomic_thread_fence(orders[i]);
        if (atomic_load_explicit(&value, memory_order_relaxed) != values[i])
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 33
int main(void)
{
    int failed = 0;
    atomic_int value;
    memory_order orders[5];
    int values[5];

    atomic_init(&value, 0);
    orders[0] = memory_order_relaxed;
    orders[1] = memory_order_acquire;
    orders[2] = memory_order_release;
    orders[3] = memory_order_acq_rel;
    orders[4] = memory_order_seq_cst;
    values[0] = 1;
    values[1] = 2;
    values[2] = 3;
    values[3] = 4;
    values[4] = 5;
    for (int i = 0; i < 5; ++i)
    {
        atomic_signal_fence(orders[i]);
        atomic_store_explicit(&value, values[i], memory_order_relaxed);
        atomic_signal_fence(orders[i]);
        if (atomic_load_explicit(&value, memory_order_relaxed) != values[i])
        {
            failed = 1;
        }
    }
    return failed;
}
#elif BUSTER_CASE == 34
int main(void)
{
    int failed = 0;
    int value = 42;
    int direct;
    int added;
    int storage[1] = { 0 };
    int *pointer = &storage[0];
    int *pointer_result;

    if (!_Generic(kill_dependency(value), int: 1, default: 0))
    {
        failed = 1;
    }
    if (!_Generic(kill_dependency(pointer), int *: 1, default: 0))
    {
        failed = 1;
    }
    direct = kill_dependency(value);
    added = kill_dependency(value + 1);
    pointer_result = kill_dependency(pointer);
    if (direct != 42)
    {
        failed = 1;
    }
    if (added != 43)
    {
        failed = 1;
    }
    if (pointer_result != pointer)
    {
        failed = 1;
    }
    return failed;
}
#else
#error "BUSTER_CASE is out of range"
#endif
