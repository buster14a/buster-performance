// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

int identity(int value) { return value; }
static inline int twice(int value) { return value + value; }
typedef int Intended(int);
typedef long Wrong(int);
typedef int (*Pointer)(int);
typedef int Pair(int, int);
typedef int Op(int);
typedef int (*OtherPointer)(unsigned);
typedef int (*Pointer2)(int);

int main(void)
{
#if BUSTER_CASE == 1
    return !__builtin_types_compatible_p(__typeof__(identity), int (int));
#elif BUSTER_CASE == 2
    return !__builtin_types_compatible_p(__typeof__(&identity), int (*)(int));
#elif BUSTER_CASE == 3
    return !__builtin_types_compatible_p(__typeof__(identity), Intended);
#elif BUSTER_CASE == 4
    return !__builtin_types_compatible_p(__typeof__(&identity), Pointer);
#elif BUSTER_CASE == 5
    return !__builtin_types_compatible_p(__typeof__(twice), Intended);
#elif BUSTER_CASE == 6
    return !__builtin_types_compatible_p(Intended, Op);
#elif BUSTER_CASE == 7
    return !__builtin_types_compatible_p(Pointer, Pointer2);
#elif BUSTER_CASE == 8
    return !__builtin_types_compatible_p(int (int), int (int));
#elif BUSTER_CASE == 9
    return __builtin_types_compatible_p(__typeof__(identity), Wrong);
#elif BUSTER_CASE == 10
    return __builtin_types_compatible_p(__typeof__(&identity), OtherPointer);
#elif BUSTER_CASE == 11
    return __builtin_types_compatible_p(Intended, Wrong);
#elif BUSTER_CASE == 12
    return __builtin_types_compatible_p(Intended, Pair);
#elif BUSTER_CASE == 13
    return __builtin_types_compatible_p(Pointer, OtherPointer);
#elif BUSTER_CASE == 14
    return __builtin_types_compatible_p(int (int), long (int));
#elif BUSTER_CASE == 15
    return !_Generic(&identity, Pointer: 1, default: 0);
#elif BUSTER_CASE == 16
    return _Generic(&identity, OtherPointer: 1, default: 0);
#else
#error "define BUSTER_CASE"
#endif
}
