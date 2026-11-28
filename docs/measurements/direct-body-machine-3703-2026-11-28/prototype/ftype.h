// The direct path's 32-bit types and the rules its generator applies to them, restated from buster's c_direct_types.c
// (FastType, ftype_*) for the body machine's prototype: the bits, a pointer's making and reading, decay, promotion and
// the usual arithmetic conversions. A complex type's row is FastComplexType as the recording dumped it.
#ifndef BODY_FTYPE_H
#define BODY_FTYPE_H

#include <stdbool.h>
#include <stdint.h>

typedef uint32_t FType;

enum
{
    T_VOID = 0, T_BOOL = 1, T_I8 = 2, T_U8 = 3, T_I16 = 4, T_U16 = 5, T_I32 = 6, T_U32 = 7, T_I64 = 8, T_U64 = 9,
    T_F32 = 10, T_F64 = 11, T_I128 = 12, T_U128 = 13, T_UNSUP16 = 14, T_UNSUP2 = 15,
};

#define FT_COMPLEX     UINT32_C(0x80000000)
#define FT_SCALAR_MASK UINT32_C(0x0000001f)
#define FT_CHAR        UINT32_C(0x00000400)
#define FT_LONG        UINT32_C(0x00000800)
#define FT_CIDX_MASK   UINT32_C(0x000fffff)
#define FT_PTR_SH      20u
#define FT_PTR_MASK    UINT32_C(0x00700000)
#define FT_CONST       UINT32_C(0x00800000)
#define FT_PCONST      UINT32_C(0x01000000)
#define FT_VOL         UINT32_C(0x02000000)
#define FT_KIND_SH     26u
#define FT_KIND_MASK   UINT32_C(0x1c000000)
#define FT_PVOL        UINT32_C(0x20000000)
#define FT_QDEEP       UINT32_C(0x40000000)
#define FT_SHAPE       (FT_COMPLEX | FT_PTR_MASK)
#define FT_PLAIN       (FT_COMPLEX | FT_PTR_MASK | FT_SCALAR_MASK)
// A type the prototype doesn't make (a pointer four deep, which the generator allocates a row for).
#define FT_NONE        UINT32_C(0xffffffff)

enum { C_NONE = 0, C_STRUCT = 1, C_UNION = 2, C_ENUM = 3, C_ARRAY = 4, C_FUNC = 5, C_PTR = 6 };

typedef struct CType CType;
struct CType
{
    uint8_t kind;
    uint8_t complete;
    uint8_t packed;
    uint8_t is_variadic;
    uint8_t abi_lo;
    uint8_t abi_hi;
    uint8_t is_oldstyle;
    uint8_t has_const_mbr;
    uint32_t size;
    uint32_t align;
    FType inner;
    uint32_t count;
    uint32_t start;
    uint32_t tag_ident;
};
_Static_assert(sizeof(CType) == 32u, "a complex type's row");

typedef struct MemberInfo MemberInfo;
struct MemberInfo
{
    FType type;
    uint32_t byte_offset;
    uint8_t bit_offset;
    uint8_t bit_width;
    uint8_t bit_unit_size;
    uint8_t bit_signed;
};
_Static_assert(sizeof(MemberInfo) == 12u, "a member's row");

static inline bool ft_has_kind(FType t, uint32_t kind) { return (t & (FT_PTR_MASK | FT_KIND_MASK)) == (kind << FT_KIND_SH); }
static inline bool ft_is_complex(FType t) { return (t & FT_COMPLEX) != 0; }
static inline uint32_t ft_ptr_depth(FType t) { return (t & FT_PTR_MASK) >> FT_PTR_SH; }
static inline bool ft_is_ptr(FType t) { return ft_ptr_depth(t) != 0 || ft_has_kind(t, C_PTR); }
static inline bool ft_is_void(FType t) { return (t & FT_PLAIN) == T_VOID; }
static inline bool ft_is_bool(FType t) { return (t & FT_PLAIN) == T_BOOL; }
static inline bool ft_is_float(FType t) { return (t & FT_SHAPE) == 0 && ((t & FT_SCALAR_MASK) == T_F32 || (t & FT_SCALAR_MASK) == T_F64); }
static inline bool ft_is_f64(FType t) { return (t & FT_PLAIN) == T_F64; }
static inline bool ft_is_i128(FType t) { return (t & FT_SHAPE) == 0 && ((t & FT_SCALAR_MASK) == T_I128 || (t & FT_SCALAR_MASK) == T_U128); }
static inline bool ft_is_array(FType t) { return ft_has_kind(t, C_ARRAY); }
static inline bool ft_is_func(FType t) { return ft_has_kind(t, C_FUNC); }
static inline bool ft_is_record(FType t) { return ft_has_kind(t, C_STRUCT) || ft_has_kind(t, C_UNION); }
static inline bool ft_is_const(FType t) { return (t & FT_CONST) != 0; }
static inline FType ft_unqual(FType t) { return t & ~(FT_CONST | FT_VOL); }
static inline FType ft_codegen(FType t) { return t & ~(FT_PVOL | FT_QDEEP); }
static inline bool ft_is_unsupported(FType t) { return !ft_is_complex(t) && (t & FT_SCALAR_MASK) >= T_UNSUP16; }

static inline bool ft_is_int(FType t)
{
    bool result = false;
    if (ft_ptr_depth(t) == 0)
    {
        const uint32_t sk = t & FT_SCALAR_MASK;
        result = ft_is_complex(t) ? ft_has_kind(t, C_ENUM) : ((sk >= T_BOOL && sk <= T_U64) || sk == T_I128 || sk == T_U128);
    }
    return result;
}

static inline bool ft_is_scalar(FType t) { return ft_is_ptr(t) || ft_is_int(t) || ft_is_float(t); }

static inline bool ft_is_signed(const CType* ct, FType t)
{
    bool result = false;
    if (ft_ptr_depth(t) == 0)
    {
        if (ft_is_complex(t)) { t = ct[t & FT_CIDX_MASK].kind == C_ENUM ? ct[t & FT_CIDX_MASK].inner : T_VOID; }
        const uint32_t sk = t & FT_SCALAR_MASK;
        result = !ft_is_complex(t) && ft_ptr_depth(t) == 0 && (sk == T_I8 || sk == T_I16 || sk == T_I32 || sk == T_I64 || sk == T_I128);
    }
    return result;
}

static inline uint32_t ft_size(const CType* ct, FType t)
{
    static const uint8_t sz[16] = { 0, 1, 1, 1, 2, 2, 4, 4, 8, 8, 4, 8, 16, 16, 16, 2 };
    uint32_t result = 8u;
    if (ft_ptr_depth(t) == 0)
    {
        if (!ft_is_complex(t)) { result = sz[t & 15u]; }
        else { result = ct[t & FT_CIDX_MASK].kind == C_PTR ? 8u : ct[t & FT_CIDX_MASK].size; }
    }
    return result;
}

static inline uint32_t ft_align(const CType* ct, FType t)
{
    static const uint8_t al[16] = { 1, 1, 1, 1, 2, 2, 4, 4, 8, 8, 4, 8, 16, 16, 16, 2 };
    uint32_t result = 8u;
    if (ft_ptr_depth(t) == 0)
    {
        if (!ft_is_complex(t)) { result = al[t & 15u]; }
        else { result = ct[t & FT_CIDX_MASK].kind == C_PTR ? 8u : (ct[t & FT_CIDX_MASK].align != 0 ? ct[t & FT_CIDX_MASK].align : 1u); }
    }
    return result;
}

// ftype_make_ptr: the pointer bits, the pointee's const and volatile kept; FT_NONE where the generator would make a row.
static inline FType ft_make_ptr(FType t)
{
    const uint32_t d = ft_ptr_depth(t);
    FType res = FT_NONE;
    if (d < 3u)
    {
        res = ft_unqual(t) + (UINT32_C(1) << FT_PTR_SH);
        if (d == 0 && ft_is_const(t)) { res |= FT_PCONST; }
        if ((t & (FT_CONST | FT_VOL)) != 0)
        {
            res |= FT_PVOL * ((uint32_t)(d == 0) & (uint32_t)((t & FT_VOL) != 0));
            res |= FT_QDEEP * (uint32_t)(d != 0);
        }
    }
    return res;
}

static inline FType ft_deref(const CType* ct, FType t)
{
    const uint32_t d = ft_ptr_depth(t);
    FType res = T_VOID;
    if (d > 0)
    {
        res = ft_unqual(t) - (UINT32_C(1) << FT_PTR_SH);
        if (d == 1u && (t & FT_PCONST) != 0) { res = (res & ~FT_PCONST) | FT_CONST; }
        if ((t & (FT_PVOL | FT_QDEEP)) != 0)
        {
            const uint32_t pointee_volatile = (uint32_t)(d == 1u) & (uint32_t)((t & FT_PVOL) != 0);
            const uint32_t level_qualified = (uint32_t)(d == 2u) & (uint32_t)((t & FT_QDEEP) != 0);
            res = (res & ~(FT_PVOL * pointee_volatile) & ~(FT_QDEEP * level_qualified)) | (FT_VOL * pointee_volatile) | (FT_CONST * level_qualified);
        }
    }
    else if (ft_has_kind(t, C_PTR))
    {
        res = ct[t & FT_CIDX_MASK].inner;
    }
    return res;
}

// An array or a function decays to a pointer; every other type is its own.
static inline FType ft_decay(const CType* ct, FType t)
{
    FType res = t;
    if (ft_is_array(t)) { res = ft_make_ptr(ct[t & FT_CIDX_MASK].inner); }
    else if (ft_is_func(t)) { res = ft_make_ptr(t); }
    return res;
}

static inline FType ft_promote(const CType* ct, FType t)
{
    if (ft_has_kind(t, C_ENUM)) { t = ct[t & FT_CIDX_MASK].inner; }
    FType res = ft_unqual(t);
    if ((t & FT_SHAPE) == 0 && (t & FT_SCALAR_MASK) >= T_BOOL && (t & FT_SCALAR_MASK) <= T_U16) { res = T_I32; }
    return res;
}

static inline FType ft_usual(const CType* ct, FType a, FType b)
{
    a = ft_promote(ct, a);
    b = ft_promote(ct, b);
    const uint32_t sa = a & FT_SCALAR_MASK;
    const uint32_t sb = b & FT_SCALAR_MASK;
    FType res = T_I32;
    if (sa == T_F64 || sb == T_F64) { res = T_F64; }
    else if (sa == T_F32 || sb == T_F32) { res = T_F32; }
    else if (sa == T_U128 || sb == T_U128) { res = T_U128; }
    else if (sa == T_I128 || sb == T_I128) { res = T_I128; }
    else if (sa == T_U64 || sb == T_U64) { res = T_U64; }
    else if (sa == T_I64 || sb == T_I64) { res = T_I64; }
    else if (sa == T_U32 || sb == T_U32) { res = T_U32; }
    return res;
}

// The class of operand C's operators take (BUSTER_FAST_OPERAND_CLASS): 0 an integer (an enum's too), 1 a floating value,
// 2 a pointer (an array's or a function's too), 3 anything else.
enum { OC_INTEGER = 0, OC_FLOATING = 1, OC_POINTER = 2, OC_OTHER = 3 };
static inline uint32_t ft_operand_class(const CType* ct, FType t)
{
    static const uint8_t scalar_class[32] = { 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3 };
    static const uint8_t complex_class[8] = { 3, 3, 3, 0, 2, 2, 2, 3 };
    uint32_t result = OC_POINTER;
    if ((t & FT_PTR_MASK) == 0)
    {
        result = ft_is_complex(t) ? complex_class[ct[t & FT_CIDX_MASK].kind & 7u] : scalar_class[t & 31u];
    }
    return result;
}

// BUSTER_FAST_TYPE_INCOMPLETE: a struct, union, enum or array not (yet) complete.
static inline bool ft_incomplete(const CType* ct, FType t)
{
    bool result = false;
    if ((t & FT_SHAPE) == FT_COMPLEX)
    {
        const CType* row = ct + (t & FT_CIDX_MASK);
        result = row->complete == 0 && row->kind != C_FUNC && row->kind != C_PTR;
    }
    return result;
}

#endif
