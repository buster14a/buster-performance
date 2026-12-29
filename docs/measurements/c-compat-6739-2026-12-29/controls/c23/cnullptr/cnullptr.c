// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C23 nullptr conformance controls for #6772. Select one independent case with
// -DBUSTER_CASE=1..16; each returns 0 only when its feature works.
#include <stddef.h>

#if BUSTER_CASE == 1
_Static_assert(sizeof(nullptr) == sizeof(nullptr_t), "nullptr has type nullptr_t");

int main(void)
{
    int result = 0;
    const _Bool implicit_value = nullptr;
    if (implicit_value != 0)
    {
        result = 1;
    }
    if ((_Bool)nullptr != 0)
    {
        result = 2;
    }
    return result;
}
#elif BUSTER_CASE == 2
typedef struct Node Node;
struct Node
{
    int value;
};

int main(void)
{
    int result = 0;
    int value = 0;
    int *object = nullptr;
    void *raw = nullptr;
    char **double_pointer = nullptr;
    Node *node = nullptr;
    int *cast_object = (int *)nullptr;
    if (object != nullptr)
    {
        result = 1;
    }
    if (raw != nullptr)
    {
        result = 2;
    }
    if (double_pointer != nullptr)
    {
        result = 3;
    }
    if (node != nullptr)
    {
        result = 4;
    }
    if (cast_object != nullptr)
    {
        result = 5;
    }
    object = &value;
    if (object == nullptr)
    {
        result = 6;
    }
    object = nullptr;
    if (object != nullptr)
    {
        result = 7;
    }
    return result;
}
#elif BUSTER_CASE == 3
typedef int (*IntFn)(int);
typedef void (*VoidFn)(void);

static int increment(int value)
{
    return value + 1;
}

int main(void)
{
    int result = 0;
    IntFn function = nullptr;
    VoidFn void_function = nullptr;
    if (function != nullptr)
    {
        result = 1;
    }
    if (void_function != nullptr)
    {
        result = 2;
    }
    function = &increment;
    if (function == nullptr)
    {
        result = 3;
    }
    if (result == 0 && function(41) != 42)
    {
        result = 4;
    }
    function = (IntFn)nullptr;
    if (function != nullptr)
    {
        result = 5;
    }
    void_function = (VoidFn)nullptr;
    if (void_function != nullptr)
    {
        result = 6;
    }
    return result;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int result = 0;
    const int *pointer_to_const = nullptr;
    volatile int *pointer_to_volatile = nullptr;
    const volatile int *pointer_to_const_volatile = nullptr;
    const void *pointer_to_const_void = nullptr;
    volatile void *pointer_to_volatile_void = nullptr;
    const volatile void *pointer_to_const_volatile_void = nullptr;
    if (pointer_to_const != nullptr)
    {
        result = 1;
    }
    if (pointer_to_volatile != nullptr)
    {
        result = 2;
    }
    if (pointer_to_const_volatile != nullptr)
    {
        result = 3;
    }
    if (pointer_to_const_void != nullptr)
    {
        result = 4;
    }
    if (pointer_to_volatile_void != nullptr)
    {
        result = 5;
    }
    if (pointer_to_const_volatile_void != nullptr)
    {
        result = 6;
    }
    return result;
}
#elif BUSTER_CASE == 5
typedef int (*IntFn)(int);

int main(void)
{
    int result = 0;
    int *const const_pointer = nullptr;
    int *volatile volatile_pointer = nullptr;
    int *const volatile const_volatile_pointer = nullptr;
    int *restrict restrict_pointer = nullptr;
    const int *const const_pointer_to_const = nullptr;
    const int *const *pointer_to_const_pointer = nullptr;
    IntFn const const_function_pointer = nullptr;
    const int *cast_pointer_to_const = (const int *)nullptr;
    if (const_pointer != nullptr)
    {
        result = 1;
    }
    if (volatile_pointer != nullptr)
    {
        result = 2;
    }
    if (const_volatile_pointer != nullptr)
    {
        result = 3;
    }
    if (restrict_pointer != nullptr)
    {
        result = 4;
    }
    if (const_pointer_to_const != nullptr)
    {
        result = 5;
    }
    if (pointer_to_const_pointer != nullptr)
    {
        result = 6;
    }
    if (const_function_pointer != nullptr)
    {
        result = 7;
    }
    if (cast_pointer_to_const != nullptr)
    {
        result = 8;
    }
    return result;
}
#elif BUSTER_CASE == 6
int main(void)
{
    int result = 0;
    int value = 0;
    int *nonnull = &value;
    int *null_object = nullptr;
    void *null_void = nullptr;
    const _Bool nonnull_equal = (nonnull == nullptr);
    const _Bool reverse_nonnull_equal = (nullptr == nonnull);
    const _Bool nonnull_not_equal = (nonnull != nullptr);
    const _Bool reverse_nonnull_not_equal = (nullptr != nonnull);
    if (nonnull_equal != 0)
    {
        result = 1;
    }
    if (reverse_nonnull_equal != 0)
    {
        result = 2;
    }
    if (nonnull_not_equal != 1)
    {
        result = 3;
    }
    if (reverse_nonnull_not_equal != 1)
    {
        result = 4;
    }
    if ((null_object == nullptr) != 1)
    {
        result = 5;
    }
    if ((nullptr == null_object) != 1)
    {
        result = 6;
    }
    if ((null_object != nullptr) != 0)
    {
        result = 7;
    }
    if ((nullptr != null_object) != 0)
    {
        result = 8;
    }
    if ((null_void == nullptr) != 1)
    {
        result = 9;
    }
    if ((nullptr == null_void) != 1)
    {
        result = 10;
    }
    return result;
}
#elif BUSTER_CASE == 7
typedef int (*IntFn)(int);

static int identity(int value)
{
    return value;
}

int main(void)
{
    int result = 0;
    IntFn function = &identity;
    IntFn null_function = nullptr;
    const int *pointer_to_const = nullptr;
    int *const const_pointer = nullptr;
    const _Bool function_is_null = (function == nullptr);
    const _Bool null_is_function = (nullptr == function);
    const _Bool function_is_not_null = (function != nullptr);
    const _Bool null_is_not_function = (nullptr != function);
    if (function_is_null != 0)
    {
        result = 1;
    }
    if (null_is_function != 0)
    {
        result = 2;
    }
    if (function_is_not_null != 1)
    {
        result = 3;
    }
    if (null_is_not_function != 1)
    {
        result = 4;
    }
    if ((null_function == nullptr) != 1)
    {
        result = 5;
    }
    if ((nullptr == null_function) != 1)
    {
        result = 6;
    }
    if ((null_function != nullptr) != 0)
    {
        result = 7;
    }
    if ((nullptr != null_function) != 0)
    {
        result = 8;
    }
    if ((pointer_to_const == nullptr) != 1)
    {
        result = 9;
    }
    if ((nullptr == const_pointer) != 1)
    {
        result = 10;
    }
    return result;
}
#elif BUSTER_CASE == 8
int main(void)
{
    int result = 0;
    int value = 0;
    int *nonnull = &value;
    int *null_object = nullptr;
    const int *pointer_to_const = &value;
    const _Bool choose_first = 1;
    const _Bool choose_second = 0;
    int *null_from_first = choose_first ? nullptr : nonnull;
    int *nonnull_from_first = choose_first ? nonnull : nullptr;
    int *nonnull_from_second = choose_second ? nullptr : nonnull;
    int *null_from_second = choose_second ? nonnull : nullptr;
    const int *null_const_from_second = choose_second ? pointer_to_const : nullptr;
    const int *nonnull_const_from_second = choose_second ? nullptr : pointer_to_const;
    if (null_from_first != nullptr)
    {
        result = 1;
    }
    if (nonnull_from_first == nullptr)
    {
        result = 2;
    }
    if (nonnull_from_second == nullptr)
    {
        result = 3;
    }
    if (null_from_second != nullptr)
    {
        result = 4;
    }
    if (null_const_from_second != nullptr)
    {
        result = 5;
    }
    if (nonnull_const_from_second == nullptr)
    {
        result = 6;
    }
    if (_Generic(choose_first ? nullptr : nonnull, int *: 1, default: 0) != 1)
    {
        result = 7;
    }
    if (_Generic(choose_second ? pointer_to_const : nullptr, const int *: 1, default: 0) != 1)
    {
        result = 8;
    }
    if (_Generic(choose_first ? nullptr : null_object, int *: 1, default: 0) != 1)
    {
        result = 9;
    }
    return result;
}
#elif BUSTER_CASE == 9
typedef int (*IntFn)(int);

static int add_two(int value)
{
    return value + 2;
}

int main(void)
{
    int result = 0;
    IntFn nonnull = &add_two;
    _Bool choose_first = 1;
    IntFn null_from_first = choose_first ? nullptr : nonnull;
    IntFn nonnull_from_first = choose_first ? nonnull : nullptr;
    choose_first = 0;
    IntFn nonnull_from_second = choose_first ? nullptr : nonnull;
    IntFn null_from_second = choose_first ? nonnull : nullptr;
    if (null_from_first != nullptr)
    {
        result = 1;
    }
    if (nonnull_from_first == nullptr)
    {
        result = 2;
    }
    if (nonnull_from_second == nullptr)
    {
        result = 3;
    }
    if (null_from_second != nullptr)
    {
        result = 4;
    }
    if (_Generic(choose_first ? nullptr : nonnull, IntFn: 1, default: 0) != 1)
    {
        result = 5;
    }
    if (_Generic(choose_first ? nonnull : nullptr, IntFn: 1, default: 0) != 1)
    {
        result = 6;
    }
    if (result == 0 && nonnull_from_first(40) != 42)
    {
        result = 7;
    }
    if (result == 0 && nonnull_from_second(40) != 42)
    {
        result = 8;
    }
    return result;
}
#elif BUSTER_CASE == 10
static _Bool object_parameter_is_null(int *pointer)
{
    return pointer == nullptr;
}

static _Bool void_parameter_is_null(void *pointer)
{
    return pointer == nullptr;
}

static _Bool const_target_parameter_is_null(const int *pointer)
{
    return pointer == nullptr;
}

static _Bool volatile_target_parameter_is_null(volatile int *pointer)
{
    return pointer == nullptr;
}

int main(void)
{
    int result = 0;
    int value = 0;
    if (!object_parameter_is_null(nullptr))
    {
        result = 1;
    }
    if (!void_parameter_is_null(nullptr))
    {
        result = 2;
    }
    if (!const_target_parameter_is_null(nullptr))
    {
        result = 3;
    }
    if (!volatile_target_parameter_is_null(nullptr))
    {
        result = 4;
    }
    if (object_parameter_is_null(&value))
    {
        result = 5;
    }
    if (const_target_parameter_is_null(&value))
    {
        result = 6;
    }
    return result;
}
#elif BUSTER_CASE == 11
typedef int (*IntFn)(int);

static int identity(int value)
{
    return value;
}

static _Bool function_parameter_is_null(IntFn function)
{
    return function == nullptr;
}

static _Bool bool_parameter_value(_Bool value)
{
    return value;
}

static _Bool const_target_parameter_is_null(const int *pointer)
{
    return pointer == nullptr;
}

int main(void)
{
    int result = 0;
    int value = 0;
    if (!function_parameter_is_null(nullptr))
    {
        result = 1;
    }
    if (function_parameter_is_null(&identity))
    {
        result = 2;
    }
    if (bool_parameter_value(nullptr))
    {
        result = 3;
    }
    if (!const_target_parameter_is_null(nullptr))
    {
        result = 4;
    }
    if (const_target_parameter_is_null(&value))
    {
        result = 5;
    }
    return result;
}
#elif BUSTER_CASE == 12
static int target;

static int *null_object_result(void)
{
    return nullptr;
}

static void *null_void_result(void)
{
    return nullptr;
}

static const int *null_const_result(void)
{
    return nullptr;
}

static const volatile int *null_const_volatile_result(void)
{
    return nullptr;
}

static int *nonnull_object_result(void)
{
    return &target;
}

int main(void)
{
    int result = 0;
    if (null_object_result() != nullptr)
    {
        result = 1;
    }
    if (null_void_result() != nullptr)
    {
        result = 2;
    }
    if (null_const_result() != nullptr)
    {
        result = 3;
    }
    if (null_const_volatile_result() != nullptr)
    {
        result = 4;
    }
    if (nonnull_object_result() == nullptr)
    {
        result = 5;
    }
    return result;
}
#elif BUSTER_CASE == 13
typedef int (*IntFn)(int);

static int increment_result(int value)
{
    return value + 1;
}

static IntFn null_function_result(void)
{
    return nullptr;
}

static IntFn nonnull_function_result(void)
{
    return &increment_result;
}

int main(void)
{
    int result = 0;
    IntFn function = null_function_result();
    if (function != nullptr)
    {
        result = 1;
    }
    function = nonnull_function_result();
    if (function == nullptr)
    {
        result = 2;
    }
    if (result == 0 && function(41) != 42)
    {
        result = 3;
    }
    return result;
}
#elif BUSTER_CASE == 14
typedef int (*IntFn)(int);
typedef struct Record Record;
struct Record
{
    int *object;
    const int *qualified;
    IntFn function;
};
typedef union Slot Slot;
union Slot
{
    IntFn function;
    int *object;
};

int main(void)
{
    int result = 0;
    int value = 0;
    Record record = {
        nullptr,
        nullptr,
        nullptr
    };
    int *array[3] = {
        nullptr,
        nullptr,
        nullptr
    };
    Slot slot = {
        nullptr
    };
    if (record.object != nullptr)
    {
        result = 1;
    }
    if (record.qualified != nullptr)
    {
        result = 2;
    }
    if (record.function != nullptr)
    {
        result = 3;
    }
    if (array[0] != nullptr)
    {
        result = 4;
    }
    if (array[1] != nullptr)
    {
        result = 5;
    }
    if (array[2] != nullptr)
    {
        result = 6;
    }
    if (slot.function != nullptr)
    {
        result = 7;
    }
    record.object = &value;
    if (record.object == nullptr)
    {
        result = 8;
    }
    record.object = nullptr;
    if (record.object != nullptr)
    {
        result = 9;
    }
    return result;
}
#elif BUSTER_CASE == 15
typedef int (*IntFn)(int);
typedef struct Inner Inner;
struct Inner
{
    int *object;
    const int *qualified;
    IntFn function;
};
typedef struct Outer Outer;
struct Outer
{
    Inner item;
    int *array[2];
};
static Outer global_outer = {
    {
        nullptr,
        nullptr,
        nullptr
    },
    {
        nullptr,
        nullptr
    }
};

int main(void)
{
    int result = 0;
    if (global_outer.item.object != nullptr)
    {
        result = 1;
    }
    if (global_outer.item.qualified != nullptr)
    {
        result = 2;
    }
    if (global_outer.item.function != nullptr)
    {
        result = 3;
    }
    if (global_outer.array[0] != nullptr)
    {
        result = 4;
    }
    if (global_outer.array[1] != nullptr)
    {
        result = 5;
    }
    return result;
}
#elif BUSTER_CASE == 16
int main(void)
{
    int result = 0;
    nullptr_t value = nullptr;
    int *object = nullptr;
    int selected = _Generic(nullptr, nullptr_t: 1, void *: 2, int *: 3, int: 4, default: 5);
    if (selected != 1)
    {
        result = 1;
    }
    selected = _Generic(value, nullptr_t: 1, void *: 2, int *: 3, default: 4);
    if (selected != 1)
    {
        result = 2;
    }
    selected = _Generic(object, int *: 1, nullptr_t: 2, default: 3);
    if (selected != 1)
    {
        result = 3;
    }
    return result;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
