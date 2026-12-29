// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// GNU __attribute__ compatibility matrix for Linux x86-64 (#6739). Compile with -DBUSTER_CASE=N for N in 1..16 in
// C17 or GNU17 mode. Each selected program is valid GNU C, checks only defined observable behavior, and returns 0 on
// success or nonzero on a mismatch.

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to a value from 1 to 16"
#endif

#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#if BUSTER_CASE == 1
// Case 1: packed record layout.
// Observable: __attribute__((packed)) removes all interior and trailing padding, so sizeof is 7, _Alignof is 1,
// tag/value/tail are at offsets 0/1/5, and fields at unaligned offsets round-trip. GCC and Clang agree on Linux
// x86-64; compilers without GNU attributes are outside this matrix.

typedef struct AttrPackedRecord AttrPackedRecord;
struct __attribute__((packed)) AttrPackedRecord
{
    unsigned char tag;
    unsigned int value;
    unsigned short tail;
};

int main(void)
{
    int failed = 0;
    AttrPackedRecord record;
    record.tag = 0x7fu;
    record.value = 0x12345678u;
    record.tail = 0x9abcu;
    failed = failed || sizeof(AttrPackedRecord) != 7u;
    failed = failed || _Alignof(AttrPackedRecord) != 1u;
    failed = failed || offsetof(AttrPackedRecord, tag) != 0u;
    failed = failed || offsetof(AttrPackedRecord, value) != 1u;
    failed = failed || offsetof(AttrPackedRecord, tail) != 5u;
    failed = failed || record.tag != 0x7fu;
    failed = failed || record.value != 0x12345678u;
    failed = failed || record.tail != 0x9abcu;
    return failed;
}

#elif BUSTER_CASE == 2
// Case 2: aligned declarations and packed/aligned combinations.
// Observable: aligned(64) raises the record alignment to 64 and pads sizeof to 64; an aligned(16) member is at offset
// 16 and makes its record 32 bytes with alignment 16; packed,aligned(4) keeps the field at offset 1, raises record
// alignment to 4, and pads sizeof to the next multiple (8). Global and local aligned records are address-aligned.
// GCC and Clang implement the same GNU layout here; compilers without GNU attributes are outside this matrix.

typedef struct AttrAlignedBlock AttrAlignedBlock;
struct __attribute__((aligned(64))) AttrAlignedBlock
{
    unsigned char bytes[3];
};

typedef struct AttrAlignedMember AttrAlignedMember;
struct AttrAlignedMember
{
    char first;
    int value __attribute__((aligned(16)));
    char last;
};

typedef struct AttrPackedAligned AttrPackedAligned;
struct __attribute__((packed, aligned(4))) AttrPackedAligned
{
    unsigned char tag;
    unsigned int value;
};

static AttrAlignedBlock attr_aligned_global;

int main(void)
{
    int failed = 0;
    AttrAlignedBlock aligned_local;
    AttrAlignedMember member;
    AttrPackedAligned packed_aligned;
    member.first = 1;
    member.value = 0x23456789;
    member.last = 2;
    packed_aligned.tag = 0x5au;
    packed_aligned.value = 0x0badc0deu;
    failed = failed || sizeof(AttrAlignedBlock) != 64u;
    failed = failed || _Alignof(AttrAlignedBlock) != 64u;
    failed = failed || (uintptr_t)&attr_aligned_global % 64u != 0u;
    failed = failed || (uintptr_t)&aligned_local % 64u != 0u;
    failed = failed || sizeof(AttrAlignedMember) != 32u;
    failed = failed || _Alignof(AttrAlignedMember) != 16u;
    failed = failed || offsetof(AttrAlignedMember, first) != 0u;
    failed = failed || offsetof(AttrAlignedMember, value) != 16u;
    failed = failed || offsetof(AttrAlignedMember, last) != 20u;
    failed = failed || member.first != 1;
    failed = failed || member.value != 0x23456789;
    failed = failed || member.last != 2;
    failed = failed || sizeof(AttrPackedAligned) != 8u;
    failed = failed || _Alignof(AttrPackedAligned) != 4u;
    failed = failed || offsetof(AttrPackedAligned, tag) != 0u;
    failed = failed || offsetof(AttrPackedAligned, value) != 1u;
    failed = failed || (uintptr_t)&packed_aligned % 4u != 0u;
    failed = failed || packed_aligned.tag != 0x5au;
    failed = failed || packed_aligned.value != 0x0badc0deu;
    return failed;
}

#elif BUSTER_CASE == 3
// Case 3: integer mode typedefs.
// Observable: mode(QI/HI/SI/DI/TI) and the byte/word/pointer spellings select integer types of 1/2/4/8/16, 1, 8 and
// pointer-size bytes while preserving the typedef's signedness; unsigned wraparound and 128-bit shifts match those
// widths. GCC and Clang support these integer modes on Linux x86-64; modes for non-integer base types and vector modes
// are vendor-dependent and are not used here.

typedef int AttrModeSignedQI __attribute__((mode(QI)));
typedef unsigned int AttrModeUnsignedQI __attribute__((__mode__(__QI__)));
typedef int AttrModeSignedHI __attribute__((mode(HI)));
typedef unsigned int AttrModeUnsignedHI __attribute__((mode(HI)));
typedef int AttrModeSignedSI __attribute__((mode(SI)));
typedef unsigned int AttrModeUnsignedSI __attribute__((mode(SI)));
typedef int AttrModeSignedDI __attribute__((mode(DI)));
typedef unsigned int AttrModeUnsignedDI __attribute__((mode(DI)));
typedef int AttrModeSignedTI __attribute__((mode(TI)));
typedef unsigned int AttrModeUnsignedTI __attribute__((mode(TI)));
typedef int AttrModeByte __attribute__((mode(byte)));
typedef int AttrModeWord __attribute__((mode(word)));
typedef int AttrModePointer __attribute__((mode(pointer)));

int main(void)
{
    int failed = 0;
    AttrModeSignedQI sqi = -1;
    AttrModeUnsignedQI uqi = (AttrModeUnsignedQI)256u;
    AttrModeSignedHI shi = -1;
    AttrModeUnsignedHI uhi = (AttrModeUnsignedHI)0xffffu;
    AttrModeSignedSI ssi = -1;
    AttrModeUnsignedSI usi = (AttrModeUnsignedSI)0xffffffffu;
    AttrModeSignedDI sdi = -1;
    AttrModeUnsignedDI udi = (AttrModeUnsignedDI)0xffffffffffffffffull;
    AttrModeSignedTI sti = (AttrModeSignedTI)1 << 100;
    AttrModeUnsignedTI uti = (AttrModeUnsignedTI)1 << 127;
    AttrModeByte mbyte = -1;
    AttrModeWord mword = -1;
    AttrModePointer mpointer = -1;
    failed = failed || sizeof(AttrModeSignedQI) != 1u;
    failed = failed || sizeof(AttrModeUnsignedQI) != 1u;
    failed = failed || sqi >= 0;
    failed = failed || uqi != 0u;
    failed = failed || sizeof(AttrModeSignedHI) != 2u;
    failed = failed || sizeof(AttrModeUnsignedHI) != 2u;
    failed = failed || shi >= 0;
    failed = failed || (unsigned int)uhi != 0xffffu;
    failed = failed || sizeof(AttrModeSignedSI) != 4u;
    failed = failed || sizeof(AttrModeUnsignedSI) != 4u;
    failed = failed || ssi >= 0;
    failed = failed || (unsigned int)usi != 0xffffffffu;
    failed = failed || sizeof(AttrModeSignedDI) != 8u;
    failed = failed || sizeof(AttrModeUnsignedDI) != 8u;
    failed = failed || sdi >= 0;
    failed = failed || (unsigned long long)udi != 0xffffffffffffffffull;
    failed = failed || sizeof(AttrModeSignedTI) != 16u;
    failed = failed || sizeof(AttrModeUnsignedTI) != 16u;
    failed = failed || sti <= 0;
    failed = failed || (sti >> 100) != 1;
    failed = failed || (uti >> 127) != 1u;
    failed = failed || sizeof(AttrModeByte) != 1u;
    failed = failed || mbyte >= 0;
    failed = failed || sizeof(AttrModeWord) != 8u;
    failed = failed || mword >= 0;
    failed = failed || sizeof(AttrModePointer) != sizeof(void*);
    failed = failed || mpointer >= 0;
    return failed;
}

#elif BUSTER_CASE == 4
// Case 4: vector_size declarations and lane arithmetic.
// Observable: vector_size(16) makes a 16-byte, 16-byte-aligned vector of four int lanes; brace initialization,
// elementwise + and *, and lane subscripting produce the four expected values per operation. GCC and Clang agree on
// the GNU integer vector extension on Linux x86-64; alignment is lowered separately in case 5.

typedef int AttrVector4 __attribute__((vector_size(16)));

int main(void)
{
    int failed = 0;
    AttrVector4 left = {
        1,
        2,
        3,
        4,
    };
    AttrVector4 right = {
        10,
        20,
        30,
        40,
    };
    AttrVector4 sum = left + right;
    AttrVector4 product = left * right;
    failed = failed || sizeof(AttrVector4) != 16u;
    failed = failed || _Alignof(AttrVector4) != 16u;
    failed = failed || sum[0] != 11;
    failed = failed || sum[1] != 22;
    failed = failed || sum[2] != 33;
    failed = failed || sum[3] != 44;
    failed = failed || product[0] != 10;
    failed = failed || product[1] != 40;
    failed = failed || product[2] != 90;
    failed = failed || product[3] != 160;
    return failed;
}

#elif BUSTER_CASE == 5
// Case 5: vector declarations with aligned(1).
// Observable: aligned(1) lowers a 16-byte vector's required alignment from 16 to 1 while preserving sizeof 16 and
// elementwise lane arithmetic. GCC and Clang both accept aligned(1) on a vector typedef for unaligned vector access;
// compilers without GNU attributes are outside this matrix.

typedef unsigned int AttrLooseVector4 __attribute__((vector_size(16), aligned(1)));
typedef unsigned char AttrLooseBytes16 __attribute__((vector_size(16), aligned(1)));

int main(void)
{
    int failed = 0;
    AttrLooseVector4 left = {
        1,
        2,
        3,
        4,
    };
    AttrLooseVector4 right = {
        4,
        3,
        2,
        1,
    };
    AttrLooseVector4 product = left * right;
    failed = failed || sizeof(AttrLooseVector4) != 16u;
    failed = failed || _Alignof(AttrLooseVector4) != 1u;
    failed = failed || sizeof(AttrLooseBytes16) != 16u;
    failed = failed || _Alignof(AttrLooseBytes16) != 1u;
    failed = failed || product[0] != 4u;
    failed = failed || product[1] != 6u;
    failed = failed || product[2] != 6u;
    failed = failed || product[3] != 4u;
    return failed;
}

#elif BUSTER_CASE == 6
// Case 6: transparent union passed through a function.
// Observable: a function parameter of transparent-union type accepts a pointer matching either pointer member
// directly, without a cast or compound literal, and the passed value reaches the function as the same pointer; an
// explicitly constructed union also works. Only pointer members with identical Linux x86-64 representation are
// used. Vendor difference: GCC and Clang differ on converting numeric arguments for transparent unions (Clang selects
// the first member, GCC passes the member bits), so no numeric member is tested.

typedef union AttrTransparentText AttrTransparentText;
union __attribute__((transparent_union)) AttrTransparentText
{
    const char* chars;
    char* editable;
};

static int attr_transparent_first(AttrTransparentText value)
{
    return (int)(unsigned char)value.chars[0];
}

int main(void)
{
    int failed = 0;
    const char fixed[] = "GNU";
    char editable[] = "attr";
    AttrTransparentText explicit_union;
    explicit_union.chars = fixed;
    failed = failed || attr_transparent_first(fixed) != (int)'G';
    failed = failed || attr_transparent_first(editable) != (int)'a';
    failed = failed || attr_transparent_first(explicit_union) != (int)'G';
    return failed;
}

#elif BUSTER_CASE == 7
// Case 7: cleanup scope and order.
// Observable: cleanup functions run when their local's block scope ends, innermost first; on every loop body exit
// including break; and on return after the return value is computed but before control reaches the caller. The trace
// therefore records 22, 11 from the nested block, 30, 31 from two loop iterations, then 77 from the return scope.
// GCC and Clang agree on GNU cleanup order and the callback's pointer-to-variable argument; compilers without GNU
// attributes are outside this matrix.

static int attr_cleanup_trace[8];
static int attr_cleanup_count;

static void attr_record_cleanup(int* value)
{
    if (attr_cleanup_count < 8)
    {
        attr_cleanup_trace[attr_cleanup_count] = *value;
    }
    attr_cleanup_count += 1;
}

static int attr_cleanup_nested(void)
{
    int result = 0;
    {
        int outer __attribute__((cleanup(attr_record_cleanup))) = 11;
        {
            int inner __attribute__((cleanup(attr_record_cleanup))) = 22;
            result = outer + inner;
        }
        result += 1;
    }
    return result;
}

static void attr_cleanup_loop(void)
{
    for (int index = 0; index < 4; index += 1)
    {
        int item __attribute__((cleanup(attr_record_cleanup))) = 30 + index;
        (void)item;
        if (index == 1)
        {
            break;
        }
    }
}

static int attr_cleanup_return(int seed)
{
    int guard __attribute__((cleanup(attr_record_cleanup))) = seed;
    (void)guard;
    return seed * 2 + 1;
}

int main(void)
{
    int failed = 0;
    attr_cleanup_count = 0;
    failed = failed || attr_cleanup_nested() != 34;
    attr_cleanup_loop();
    failed = failed || attr_cleanup_return(77) != 155;
    failed = failed || attr_cleanup_count != 5;
    failed = failed || attr_cleanup_trace[0] != 22;
    failed = failed || attr_cleanup_trace[1] != 11;
    failed = failed || attr_cleanup_trace[2] != 30;
    failed = failed || attr_cleanup_trace[3] != 31;
    failed = failed || attr_cleanup_trace[4] != 77;
    return failed;
}

#elif BUSTER_CASE == 8
// Case 8: weak symbols observed through a direct call or a checked optional call.
// Observable: an undefined weak function reference compares equal to null on Linux ELF, and its direct call executes
// only when the symbol is present; here it is absent, so the fallback value remains. A weak definition is still
// called directly and returns its value. Symbol binding itself is not inspected; the observable runtime results are
// the guarded call's outcome and the weak definition's result. GCC and Clang on ELF agree; non-ELF linkers may differ.

extern int attr_weak_absent(int value) __attribute__((weak));

__attribute__((weak)) int attr_weak_defined(int value)
{
    return value * 2 + 3;
}

int main(void)
{
    int failed = 0;
    int result = 60;
    int (*const optional)(int) = attr_weak_absent;
    if (optional != 0)
    {
        result = attr_weak_absent(5);
    }
    failed = failed || optional != 0;
    failed = failed || result != 60;
    failed = failed || attr_weak_defined(4) != 11;
    return failed;
}

#elif BUSTER_CASE == 9
// Case 9: visibility attributes through direct calls.
// Observable: hidden, protected and default functions remain directly callable and return their expected values.
// Their ELF symbol visibility metadata is not observable from inside this C program, so only direct-call behavior and
// warning-free acceptance are asserted here; inspecting the object file is outside this matrix. GCC and Clang agree
// on these visibility spellings for Linux ELF; compilers without GNU attributes are outside this matrix.

__attribute__((visibility("hidden"))) int attr_visibility_hidden(int value)
{
    return value + 1;
}

__attribute__((visibility("protected"))) int attr_visibility_protected(int value)
{
    return value * 3;
}

__attribute__((visibility("default"))) int attr_visibility_default(int value)
{
    return value - 2;
}

int main(void)
{
    int failed = 0;
    failed = failed || attr_visibility_hidden(5) != 6;
    failed = failed || attr_visibility_protected(4) != 12;
    failed = failed || attr_visibility_default(10) != 8;
    return failed;
}

#elif BUSTER_CASE == 10
// Case 10: alias definitions for a function and an object.
// Observable: direct calls through the function alias return the target's result, the alias function pointer equals
// the target pointer, and the object alias has the target's address, initial value and storage: a store through
// either name is read through the other. GCC and Clang agree on ELF aliases in one translation unit; aliasing a
// symbol defined in another translation unit or using a mismatched type is outside this case.

int attr_alias_target(int value)
{
    return value * 5 + 1;
}

int attr_alias_function(int value) __attribute__((alias("attr_alias_target")));

int attr_alias_storage = 17;
extern int attr_alias_object __attribute__((alias("attr_alias_storage")));

int main(void)
{
    int failed = 0;
    int (*const target_pointer)(int) = attr_alias_target;
    int (*const alias_pointer)(int) = attr_alias_function;
    failed = failed || attr_alias_function(6) != 31;
    failed = failed || target_pointer != alias_pointer;
    failed = failed || &attr_alias_object != &attr_alias_storage;
    failed = failed || attr_alias_object != 17;
    attr_alias_object = 29;
    failed = failed || attr_alias_storage != 29;
    attr_alias_storage = 41;
    failed = failed || attr_alias_object != 41;
    return failed;
}

#elif BUSTER_CASE == 11
// Case 11: warn_unused_result and unused declarations without warnings.
// Observable: a warn_unused_result function returns its value and that result is consumed; an unused parameter and an
// unused local marked unused compile cleanly with -Wunused-parameter and -Wunused-variable (for example under
// -Werror) and do not affect the result. These attributes are diagnostic only, so runtime values match ordinary
// functions. GCC and Clang support these spellings; compilers without GNU attributes are outside this matrix.

__attribute__((warn_unused_result)) static int attr_warn_result(int value, int ignored __attribute__((unused)))
{
    int scratch __attribute__((unused)) = value + 1;
    return value * 3 + 2;
}

int main(void)
{
    int failed = 0;
    int observed = attr_warn_result(7, 99);
    failed = failed || observed != 23;
    return failed;
}

#elif BUSTER_CASE == 12
// Case 12: may_alias type and byte-buffer access.
// Observable: may_alias leaves the unsigned int type's size (4) and alignment (4) unchanged, while accesses through
// AttrMayAliasWord* to an aligned byte buffer read and write the same native representation as memcpy without
// TBAA assumptions. The storage is explicitly over-aligned and holds an unsigned int representation, so there is no
// alignment or trap hazard; no serialization or byte-order assumption is made. GCC and Clang both support may_alias;
// C17 alone does not authorize this access, which is why the type carries the GNU attribute.

typedef unsigned int AttrMayAliasWord __attribute__((may_alias));

int main(void)
{
    int failed = 0;
    _Alignas(4) unsigned char storage[sizeof(AttrMayAliasWord)];
    AttrMayAliasWord expected = 0x89abcdefu;
    AttrMayAliasWord replacement = 0x13579bdfu;
    AttrMayAliasWord observed;
    const AttrMayAliasWord* read_pointer;
    AttrMayAliasWord* write_pointer;
    memcpy(storage, &expected, sizeof(expected));
    read_pointer = (const AttrMayAliasWord*)(const void*)storage;
    observed = *read_pointer;
    failed = failed || sizeof(AttrMayAliasWord) != sizeof(unsigned int);
    failed = failed || _Alignof(AttrMayAliasWord) != 4u;
    failed = failed || observed != expected;
    write_pointer = (AttrMayAliasWord*)(void*)storage;
    *write_pointer = replacement;
    memcpy(&observed, storage, sizeof(observed));
    failed = failed || observed != replacement;
    return failed;
}

#elif BUSTER_CASE == 13
// Case 13: const function attribute.
// Observable: a const function depends only on its arguments and has no side effects; direct calls return the
// expected arithmetic values for positive and negative inputs. No memory is read or written by the function, so the
// promise is satisfied; GCC and Clang both accept const on functions. Violating the promise would be undefined, so
// this case uses pure integer arithmetic only.

__attribute__((const)) static int attr_const_mix(int left, int right)
{
    return left * 3 + right * 7 - 5;
}

int main(void)
{
    int failed = 0;
    failed = failed || attr_const_mix(4, -2) != -7;
    failed = failed || attr_const_mix(-3, 5) != 21;
    return failed;
}

#elif BUSTER_CASE == 14
// Case 14: pure function attribute with memory reads.
// Observable: a pure function may read memory but must not write it or have other side effects; direct calls see the
// updated value after the pointed-to object is changed between calls. Using const here instead would forbid reading
// memory through the pointer and violate the attribute's contract. GCC and Clang both support pure on functions.

__attribute__((pure)) static int attr_pure_read(const int* pointer)
{
    return *pointer + 1;
}

int main(void)
{
    int failed = 0;
    int value = 41;
    int first = attr_pure_read(&value);
    int second;
    value = 99;
    second = attr_pure_read(&value);
    failed = failed || first != 42;
    failed = failed || second != 100;
    return failed;
}

#elif BUSTER_CASE == 15
// Case 15: constructor priorities.
// Observable: both constructors run before main, and priority 101 runs before priority 200 even though the 200
// definition appears first in the source. The trace records 101 then 200 and the count is 2. GCC and Clang agree on
// ELF constructor priority ordering (lower first) on Linux; constructors with equal priority have unspecified order,
// so this case uses distinct priorities. Non-ELF object formats and compilers without GNU attributes are outside
// this matrix.

static int attr_ctor_trace[4];
static int attr_ctor_count;

__attribute__((constructor(200))) static void attr_ctor_late(void)
{
    if (attr_ctor_count < 4)
    {
        attr_ctor_trace[attr_ctor_count] = 200;
    }
    attr_ctor_count += 1;
}

__attribute__((constructor(101))) static void attr_ctor_early(void)
{
    if (attr_ctor_count < 4)
    {
        attr_ctor_trace[attr_ctor_count] = 101;
    }
    attr_ctor_count += 1;
}

int main(void)
{
    int failed = 0;
    failed = failed || attr_ctor_count != 2;
    failed = failed || attr_ctor_trace[0] != 101;
    failed = failed || attr_ctor_trace[1] != 200;
    return failed;
}

#elif BUSTER_CASE == 16
// Case 16: noreturn function attribute.
// Observable: a noreturn function transfers control away through longjmp and never returns to its caller; the
// setjmp site resumes with the supplied nonzero code 7, and the helper reports success only for that code. The
// setjmp call is the operand of an equality test with a constant in an if controlling expression, a standard-C
// permitted context. The function always calls longjmp, satisfying noreturn; GCC and Clang both accept the attribute
// and standard setjmp/longjmp on Linux x86-64.

static jmp_buf attr_jump_buffer;

__attribute__((noreturn)) static void attr_jump_out(int code)
{
    longjmp(attr_jump_buffer, code);
}

static int attr_noreturn_case(void)
{
    volatile int result = 1;
    if (setjmp(attr_jump_buffer) != 7)
    {
        attr_jump_out(7);
    }
    else
    {
        result = 0;
    }
    return result;
}

int main(void)
{
    int failed = 0;
    failed = failed || attr_noreturn_case() != 0;
    return failed;
}

#else
#error "BUSTER_CASE must be a value from 1 to 16"
#endif
