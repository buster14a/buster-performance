// The sweep: the records of a body's expressions typed in their postfix order, each operator's value from its operands'
// records, with the checks that decide whether the full pipeline would question the operator; an expression's context
// after its last record; and a statement refused where any of its records is.
//
// The rules are the generator's (c_direct_cc.c: fast_expr_reduce_top, fast_expr_reduce_unary, fast_expr_reduce_ternary,
// fval_emit_binary, fval_emit_call, fval_store, fast_cc_check_implicit_conv), restated on records. A check whose
// answer needs more than a record holds refuses the statement (R_*), which the generator then compiles as today.
#ifndef BODY_SWEEP_H
#define BODY_SWEEP_H

#include "body.h"

#ifndef PASS_NOINLINE
#define PASS_NOINLINE
#endif

static inline void node_refuse(Node* n, uint8_t why)
{
    if (n->refuse == 0) { n->refuse = why; }
}

// A conditional's constant arms (FastArmsKind, BUSTER_FARMS_*): the kind in the low 2 bits of a value's `place`, the
// description above.
enum { ARMS_NONE = 0, ARMS_BITS = 1, ARMS_FLOAT = 2, ARMS_FLOATING = 3 };
#define ARMS_ZERO 0x10000u
#define ARMS_NONZERO 0x20000u
#define ARMS_VARIABLE 0x40000u
#define ARMS_FLOAT_BOOL 0x1u
#define ARMS_FLOAT_INT(log2, sign) (UINT32_C(2) << ((log2) * 2u + (sign)))
typedef struct Arm Arm;
struct Arm
{
    int64_t value;
    uint8_t kind;
    uint8_t not_null_literal;
};

static uint32_t value_bits(int64_t value, bool unsigned_value)
{
    uint32_t bits = 0;
    if (value < 0 && !unsigned_value) { bits = (64u - (uint32_t)__builtin_clrsbll(value)) << 8; }
    else { bits = value == 0 ? 0u : 64u - (uint32_t)__builtin_clzll((uint64_t)value); }
    return bits;
}

static bool int_bits_quiet(uint32_t bits, uint32_t target, bool dst_signed, bool src_signed)
{
    const uint32_t positive = bits & 0xffu;
    const uint32_t negative = (bits >> 8) & 0xffu;
    return negative <= target && (positive < target || (positive == target && (!dst_signed || !src_signed)));
}

static uint32_t float_summary(double d)
{
    uint32_t summary = (uint32_t)((d == 0.0) | (d == 1.0)) * ARMS_FLOAT_BOOL;
    for (uint32_t log2 = 0; log2 < 4u; log2 += 1)
    {
        const double half = (double)(UINT64_C(1) << ((8u << log2) - 1u));
        for (uint32_t sign = 0; sign < 2u; sign += 1)
        {
            const double top = sign != 0 ? half : 2.0 * half;
            const double bottom = sign != 0 ? -half : 0.0;
            const bool kept = d == d && d >= bottom && d < top && (d >= 0.0 ? (double)(uint64_t)d == d : (double)(int64_t)d == d);
            summary |= (uint32_t)kept * ARMS_FLOAT_INT(log2, sign);
        }
    }
    return summary;
}

static double fimm_double(const Node* v)
{
    double d = 0.0;
    if (ft_is_f64(v->type)) { memcpy(&d, &v->imm, 8); }
    else { float f = 0.0f; const uint32_t b = (uint32_t)v->imm; memcpy(&f, &b, 4); d = (double)f; }
    return d;
}

static Arm arm_of(const Machine* m, const Node* v)
{
    Arm arm = { 0 };
    if ((v->vk & VK_IMM) != 0 && !ft_is_ptr(v->type))
    {
        const bool unsigned64 = ft_size(m->ctypes, v->type) == 8u && !ft_is_signed(m->ctypes, v->type);
        arm.kind = ARMS_BITS;
        arm.value = (int64_t)(value_bits(v->imm, unsigned64) | (v->imm == 0 ? ARMS_ZERO : ARMS_NONZERO));
        arm.not_null_literal = (uint8_t)(v->imm != 0 || (v->marks & MARK_NONLITERAL) != 0);
    }
    else if ((v->vk & VK_FIMM) != 0)
    {
        arm.kind = ARMS_FLOAT;
        arm.value = (int64_t)float_summary(fimm_double(v));
        arm.not_null_literal = 1u;
    }
    else if ((v->marks & MARK_CONST_ARMS) != 0)
    {
        arm.kind = (uint8_t)(v->place & 3u);
        arm.value = (int64_t)(v->place >> 2);
        arm.not_null_literal = 1u;
    }
    return arm;
}

static Arm arms_merge(Arm a, Arm b)
{
    Arm r = a.kind == ARMS_NONE ? b : a;
    if (a.kind != ARMS_NONE && b.kind != ARMS_NONE)
    {
        const uint32_t abits = a.kind == ARMS_FLOAT ? 0u : (uint32_t)a.value;
        const uint32_t bbits = b.kind == ARMS_FLOAT ? 0u : (uint32_t)b.value;
        const uint32_t positive = (abits & 0xffu) > (bbits & 0xffu) ? (abits & 0xffu) : (bbits & 0xffu);
        const uint32_t negative = (abits & 0xff00u) > (bbits & 0xff00u) ? (abits & 0xff00u) : (bbits & 0xff00u);
        r.kind = a.kind == ARMS_BITS && b.kind == ARMS_BITS ? ARMS_BITS : ARMS_FLOATING;
        r.value = (int64_t)(positive | negative | ((abits | bbits) & (ARMS_ZERO | ARMS_NONZERO | ARMS_VARIABLE)));
        r.not_null_literal = (uint8_t)(a.not_null_literal | b.not_null_literal);
    }
    else if (r.kind != ARMS_NONE && r.kind != ARMS_FLOAT)
    {
        r.value |= (int64_t)ARMS_VARIABLE;
    }
    return r;
}

// Whether a value is a condition the full pipeline takes quietly (BUSTER_FAST_CONDITION_QUIET).
static bool condition_quiet(const Machine* m, const Node* v)
{
    bool quiet = true;
    if ((v->vk & VK_FLAGS) == 0)
    {
        const FType t = v->type;
        const bool arms = (v->marks & MARK_CONST_ARMS) != 0 && (v->place & 3u) == ARMS_BITS && ((v->place >> 2) & ARMS_VARIABLE) == 0 &&
                          ((v->place >> 2) & (ARMS_ZERO | ARMS_NONZERO)) != (ARMS_ZERO | ARMS_NONZERO);
        const bool questioned = ft_operand_class(m->ctypes, t) == OC_OTHER || ft_is_array(t) || ft_is_func(t) || (v->vk & (VK_ADDR | VK_FUNC)) != 0 ||
                                ((v->vk & VK_IMM) != 0 && (v->marks & MARK_SHIFTED) != 0) || arms;
        quiet = !questioned;
    }
    return quiet;
}

// fast_cc_types_redeclarable: two types alike part by part (a function's result and parameters, an array's element and
// count, a deep pointer's target).
static bool types_redeclarable(const Machine* m, FType a, FType b)
{
    FType left[64];
    FType right[64];
    uint32_t count = 1;
    bool same = true;
    left[0] = a;
    right[0] = b;
    while (count != 0 && same)
    {
        count -= 1u;
        const FType x = left[count];
        const FType y = right[count];
        if (x == y) { continue; }
        const bool complex = ft_is_complex(x) && ft_is_complex(y);
        const CType* cx = m->ctypes + (complex ? (x & FT_CIDX_MASK) : 0u);
        const CType* cy = m->ctypes + (complex ? (y & FT_CIDX_MASK) : 0u);
        const uint32_t kind = cx->kind;
        const bool shaped = complex && ((x ^ y) & ~FT_CIDX_MASK) == 0 && kind == cy->kind && (kind == C_FUNC || kind == C_ARRAY || kind == C_PTR);
        same = shaped;
        if (!shaped) { break; }
        if (kind == C_FUNC)
        {
            const bool none = cx->is_oldstyle != cy->is_oldstyle;
            const CType* proto = cx->is_oldstyle != 0 ? cy : cx;
            same = none ? (proto->count == 0 && proto->is_variadic == 0) : (cx->count == cy->count && cx->is_variadic == cy->is_variadic);
            same = same && count + 1u + (none ? 0u : cx->count) <= 64u;
            if (same)
            {
                left[count] = cx->inner;
                right[count] = cy->inner;
                count += 1u;
                for (uint32_t i = 0; !none && i < cx->count; i += 1)
                {
                    left[count] = ft_unqual(m->param_types[cx->start + i]);
                    right[count] = ft_unqual(m->param_types[cy->start + i]);
                    count += 1u;
                }
            }
        }
        else
        {
            same = (kind == C_PTR || cx->count == cy->count || cx->complete == 0 || cy->complete == 0) && count < 64u;
            if (same)
            {
                left[count] = cx->inner;
                right[count] = cy->inner;
                count += 1u;
            }
        }
    }
    return same;
}

// fast_cc_pointer_pair_valid: two pointers of different types under `op` (a comparison's token, or K_QUESTION for a
// conditional's arms).
static bool pointer_pair_valid(const Machine* m, uint32_t op, FType lt, FType rt)
{
    const FType le = ft_codegen(ft_unqual(ft_deref(m->ctypes, lt)));
    const FType re = ft_codegen(ft_unqual(ft_deref(m->ctypes, rt)));
    const bool equality = op == K_EQ || op == K_NE;
    const bool arms = op == K_QUESTION;
    const bool l_void = le == T_VOID;
    const bool r_void = re == T_VOID;
    return le == re || (equality && (l_void || r_void)) || (arms && ((l_void && !ft_is_func(re)) || (r_void && !ft_is_func(le)))) ||
           (!l_void && !r_void && types_redeclarable(m, le, re));
}

// BUSTER_FAST_INT_SETTLED: an integer constant that converts quietly to a scalar target of kind DKIND beyond doubt.
static bool int_settled(int64_t value, uint32_t skind, uint32_t dkind)
{
    static const int64_t lo[32] = { 1, INT32_MIN, -128, -128, -128, -128, INT32_MIN, INT32_MIN, INT32_MIN, INT32_MIN, -128, INT32_MIN, 1, 1, 1, 1,
                                    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    static const int64_t hi[32] = { 0, INT32_MAX, 127, 255, 32767, 65535, INT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX, 127, INT32_MAX, 0, 0, 0, 0,
                                    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    return (skind != T_U64 || value >= 0) && value >= lo[dkind & 31u] && value <= hi[dkind & 31u];
}

// fast_cc_constant_conversion_quiet.
static bool constant_conversion_quiet(const Machine* m, FType dst_t, const Node* src)
{
    const FType dt = ft_unqual(dst_t);
    const FType st = ft_decay(m->ctypes, src->type);
    const bool imm = (src->vk & VK_IMM) != 0;
    const bool fimm = (src->vk & VK_FIMM) != 0;
    const uint32_t arms = imm || fimm ? ARMS_NONE : (src->place & 3u);
    const bool unsigned64 = imm && ft_size(m->ctypes, st) == 8u && !ft_is_signed(m->ctypes, st);
    const bool is_int = imm || arms == ARMS_BITS;
    const bool is_float = fimm || arms == ARMS_FLOAT;
    const uint32_t bits = imm ? value_bits(src->imm, unsigned64) : (src->place >> 2);
    uint32_t fsummary = 0;
    if (fimm) { fsummary = float_summary(fimm_double(src)); }
    else if (arms == ARMS_FLOAT) { fsummary = src->place >> 2; }
    bool quiet = false;
    if (!is_int && !is_float && arms != ARMS_FLOATING) { quiet = false; }
    else if (ft_is_ptr(dt))
    {
        quiet = !imm || !ft_is_int(st) || src->imm != 0 || (src->marks & MARK_NONLITERAL) == 0;
        quiet = quiet && arms == ARMS_NONE;
    }
    else if (ft_is_complex(dt))
    {
        const uint32_t cidx = dt & FT_CIDX_MASK;
        const uint32_t enumerator = (src->lasting & LAST_ENUMERATOR) != 0 ? src->place : 0u;
        quiet = arms == ARMS_NONE && m->ctypes[cidx].kind == C_ENUM && ft_ptr_depth(dt) == 0 && (!imm || enumerator == 0 || enumerator == cidx);
    }
    else if (ft_is_bool(dt)) { quiet = is_int || (is_float && (fsummary & ARMS_FLOAT_BOOL) != 0); }
    else if (ft_is_float(dt))
    {
        const uint32_t significand = ft_is_f64(dt) ? 53u : 24u;
        quiet = is_float || ((bits & 0xffu) <= significand && ((bits >> 8) & 0xffu) <= significand + 1u);
    }
    else if (ft_is_int(dt) && !ft_is_i128(dt) && !ft_is_i128(st))
    {
        const uint32_t width = ft_size(m->ctypes, dt);
        const bool dst_signed = ft_is_signed(m->ctypes, dt);
        if (is_int) { quiet = int_bits_quiet(bits, width * 8u, dst_signed, ft_is_signed(m->ctypes, st)); }
        else if (is_float) { quiet = (fsummary & ARMS_FLOAT_INT((uint32_t)__builtin_ctz(width), (uint32_t)dst_signed)) != 0; }
    }
    return quiet;
}

// An implicit conversion of SRC to DST_T (an assignment's, an argument's, a return's, an initializer's): 0 where the
// full pipeline takes it quietly, else why the statement is refused (fast_cc_check_implicit_conv and its full form).
PASS_NOINLINE static uint8_t conversion_check(const Machine* m, FType dst_t, const Node* src)
{
    const FType dt = ft_unqual(dst_t);
    const FType st = ft_decay(m->ctypes, src->type);
    uint8_t why = R_NONE;
    if (st == FT_NONE) { return R_TYPE; }
    // A conversion to the source's own type (a scalar's or a pointer's) questions nothing.
    if (dt == ft_unqual(src->type) && (src->type & FT_SHAPE) != FT_COMPLEX) { return R_NONE; }
    if (dt == ft_unqual(st)) { return R_NONE; }
    const bool imm = (src->vk & VK_IMM) != 0;
    const bool fimm = (src->vk & VK_FIMM) != 0;
    const bool arms = (src->marks & MARK_CONST_ARMS) != 0;
    const uint32_t dkind = dt & FT_SCALAR_MASK;
    const bool dst_scalar = (dt & FT_SHAPE) == 0;
    {
        const uint32_t skind = src->type & FT_SCALAR_MASK;
        const bool small_integer = imm && ((dt | src->type) & FT_SHAPE) == 0 && (uint64_t)src->imm + 128u < 256u && dkind - T_I8 <= T_U64 - T_I8 &&
                                   skind - T_BOOL <= T_U64 - T_BOOL && (skind != T_U64 || src->imm >= 0) && !arms;
        const bool questioned = ((dt | st) & FT_SHAPE) != 0 || imm || fimm || arms || (dt & FT_PLAIN) == T_BOOL || (dt & FT_PLAIN) == T_VOID || (st & FT_PLAIN) == T_VOID;
        if (!questioned || small_integer) { return R_NONE; }
    }
    if (imm || fimm || arms)
    {
        const uint32_t skind = src->type & FT_PLAIN;
        const bool small = imm && dst_scalar && int_settled(src->imm, skind, dkind);
        const bool dst_pointer = (dt & FT_PTR_MASK) != 0;
        const bool src_pointer = (src->type & FT_PTR_MASK) != 0;
        const bool null_literal = imm && dst_pointer && (src_pointer || (src->imm == 0 && (src->marks & MARK_NONLITERAL) == 0));
        const bool floating = fimm && dst_scalar && (dkind == T_F32 || dkind == T_F64);
        if (!(small || null_literal || floating) && !constant_conversion_quiet(m, dst_t, src)) { return R_QUESTIONED; }
    }
    if (ft_is_complex(dt) && ft_is_complex(st) && ((dt | st) & FT_PTR_MASK) == 0 && dt != st)
    {
        if (m->ctypes[dt & FT_CIDX_MASK].kind == C_ENUM || m->ctypes[st & FT_CIDX_MASK].kind == C_ENUM) { return R_QUESTIONED; }
    }
    if (dkind == T_BOOL && dst_scalar && !condition_quiet(m, src)) { return R_QUESTIONED; }
    {
        const bool d_record_or_void = ft_is_record(dt) || ft_is_void(dt);
        const bool s_record_or_void = ft_is_record(st) || ft_is_void(st);
        const bool shapes = (dt & FT_SHAPE) == FT_COMPLEX || (st & FT_SHAPE) == FT_COMPLEX || ft_is_void(dt) || ft_is_void(st);
        if (shapes && (d_record_or_void || s_record_or_void) && ft_codegen(dt) != ft_codegen(ft_unqual(st))) { return R_QUESTIONED; }
    }
    const bool dp = ft_is_ptr(dt);
    const bool sp = ft_is_ptr(st);
    if (dp && !sp)
    {
        why = ft_is_int(st) && imm && src->imm == 0 ? R_NONE : R_QUESTIONED;
    }
    else if (!dp && sp)
    {
        why = ft_is_bool(dt) ? R_NONE : R_QUESTIONED;
    }
    else if (dp && sp)
    {
        const FType d0 = ft_deref(m->ctypes, dt);
        const FType s0 = ft_deref(m->ctypes, st);
        const bool s_const = (s0 & FT_CONST) != 0;
        const bool s_vol = (s0 & FT_VOL) != 0;
        const bool d_const = (d0 & FT_CONST) != 0;
        const bool d_vol = (d0 & FT_VOL) != 0;
        const uint32_t deep = FT_PCONST | FT_PVOL | FT_QDEEP;
        const bool void_pointee = ft_is_void(d0) || ft_is_void(s0);
        const bool nested = !void_pointee && ft_is_complex(s0) == ft_is_complex(d0) && ((s0 ^ d0) & deep) != 0;
        const FType du = ft_unqual(d0);
        const FType su = ft_unqual(s0);
        if ((s_const && !d_const) || (s_vol && !d_vol) || nested) { why = R_QUESTIONED; }
        else if (void_pointee || du == su) { why = R_NONE; }
        else if (!ft_is_complex(du) && !ft_is_complex(su))
        {
            const bool alike = ft_ptr_depth(du) == ft_ptr_depth(su) && (du & FT_SCALAR_MASK) == (su & FT_SCALAR_MASK) && ((du ^ su) & (FT_CHAR | FT_LONG)) == 0;
            why = alike ? R_NONE : R_QUESTIONED;
        }
        else if (ft_is_complex(du) && ft_is_complex(su))
        {
            const CType* dct = m->ctypes + (du & FT_CIDX_MASK);
            const CType* sct = m->ctypes + (su & FT_CIDX_MASK);
            if (dct->kind != sct->kind) { why = R_QUESTIONED; }
            else if (dct->kind == C_STRUCT || dct->kind == C_UNION) { why = R_QUESTIONED; }
            else { why = types_redeclarable(m, du, su) ? R_NONE : R_QUESTIONED; }
        }
        else { why = R_QUESTIONED; }
    }
    return why;
}

// fval_convert's fold of an integer constant to an integer or pointer type of DST's size and sign.
static inline int64_t imm_convert(const Machine* m, int64_t value, FType dst)
{
    uint64_t x = (uint64_t)value;
    const uint32_t dsz = ft_size(m->ctypes, dst);
    const bool dsgn = ft_is_signed(m->ctypes, dst);
    if (dsz == 1u) { x = dsgn ? (uint64_t)(int64_t)(int8_t)x : (x & 0xffu); }
    else if (dsz == 2u) { x = dsgn ? (uint64_t)(int64_t)(int16_t)x : (x & 0xffffu); }
    else if (dsz == 4u) { x = dsgn ? (uint64_t)(int64_t)(int32_t)x : (x & 0xffffffffu); }
    return (int64_t)x;
}

// A value converted to DST as fval_convert leaves it: the type, and a constant's value (or the statement refused where
// the constant's conversion is one the prototype doesn't fold: to or from a floating type but the plain cases).
static void value_convert(const Machine* m, Node* out, const Node* v, FType dst)
{
    const FType dst_u = ft_unqual(dst);
    if (ft_is_void(dst_u)) { out->type = T_VOID; out->vk = 0; return; }
    out->type = dst_u;
    if ((v->vk & VK_IMM) != 0)
    {
        if (ft_is_float(dst_u))
        {
            const double d = ft_is_signed(m->ctypes, ft_decay(m->ctypes, v->type)) ? (double)v->imm : (double)(uint64_t)v->imm;
            out->vk = (uint8_t)((out->vk & ~VK_IMM) | VK_FIMM);
            if (ft_is_f64(dst_u)) { memcpy(&out->imm, &d, 8); }
            else { const float f = (float)d; uint32_t b = 0; memcpy(&b, &f, 4); out->imm = (int64_t)(uint64_t)b; }
        }
        else if (ft_is_bool(dst_u)) { out->imm = v->imm != 0; }
        else if (ft_is_i128(dst_u) || ft_is_i128(v->type)) { node_refuse(out, R_TYPE); }
        else { out->imm = imm_convert(m, v->imm, dst_u); }
    }
    else if ((v->vk & VK_FIMM) != 0)
    {
        const double d = fimm_double(v);
        if (ft_is_float(dst_u))
        {
            if (ft_is_f64(dst_u)) { memcpy(&out->imm, &d, 8); }
            else { const float f = (float)d; uint32_t b = 0; memcpy(&b, &f, 4); out->imm = (int64_t)(uint64_t)b; }
        }
        else
        {
            // A floating constant to an integer: folded where the integer holds it, else the generator's own refusal.
            const bool to_signed = ft_is_signed(m->ctypes, dst_u);
            const bool in_range = d == d && (to_signed ? (d >= -9223372036854775808.0 && d < 9223372036854775808.0) : (d > -1.0 && d < 18446744073709551616.0));
            if (!ft_is_bool(dst_u) && !in_range) { node_refuse(out, R_CONSTANT); }
            else
            {
                uint64_t x = ft_is_bool(dst_u) ? (d != 0.0 ? 1u : 0u) : to_signed ? (uint64_t)(int64_t)d : (uint64_t)d;
                out->imm = ft_is_bool(dst_u) ? (int64_t)x : imm_convert(m, (int64_t)x, dst_u);
                out->vk = (uint8_t)((out->vk & ~VK_FIMM) | VK_IMM);
            }
        }
    }
}

// The operands C allows a binary operator, by their classes (fast_binary_refused), a bit a pair (left * 4 + right).
static const uint16_t binary_refused[N_COUNT] = {
    [N_MUL] = 0xffccu, [N_DIV] = 0xffccu, [N_MOD] = 0xfffeu, [N_AND] = 0xfffeu, [N_OR] = 0xfffeu, [N_XOR] = 0xfffeu, [N_SHL] = 0xfffeu, [N_SHR] = 0xfffeu,
    [N_ADD] = 0xfec8u, [N_SUB] = 0xfaccu, [N_LT] = 0xfbccu, [N_GT] = 0xfbccu, [N_LE] = 0xfbccu, [N_GE] = 0xfbccu, [N_EQ] = 0xfbccu, [N_NE] = 0xfbccu,
};

// An operand's own operator that C's precedence would question under another (fast_expr_operand_class and its two
// conflict tables), by the token that made the value.
#define PC_ADDITIVE 0x01u
#define PC_EQUALITY 0x02u
#define PC_RELATIONAL 0x04u
#define PC_NOT 0x08u
static const uint8_t precedence_class[128] = {
    [K_PLUS] = PC_ADDITIVE, [K_MINUS] = PC_ADDITIVE, [K_EQ] = PC_EQUALITY, [K_NE] = PC_EQUALITY,
    [K_LT] = PC_RELATIONAL, [K_GT] = PC_RELATIONAL, [K_LE] = PC_RELATIONAL, [K_GE] = PC_RELATIONAL, [K_BANG] = PC_NOT,
};
static const uint8_t precedence_any[128] = {
    [K_LSHIFT] = PC_ADDITIVE, [K_RSHIFT] = PC_ADDITIVE, [K_AMP] = PC_EQUALITY | PC_RELATIONAL, [K_PIPE] = PC_EQUALITY | PC_RELATIONAL,
    [K_CARET] = PC_EQUALITY | PC_RELATIONAL, [K_LT] = PC_RELATIONAL, [K_GT] = PC_RELATIONAL, [K_LE] = PC_RELATIONAL, [K_GE] = PC_RELATIONAL,
};
static const uint8_t precedence_left[128] = {
    [K_EQ] = PC_NOT, [K_NE] = PC_NOT, [K_LT] = PC_NOT, [K_GT] = PC_NOT, [K_LE] = PC_NOT, [K_GE] = PC_NOT,
};

static inline bool node_is_comparison(uint32_t op) { return op >= N_LT && op <= N_NE; }

// A binary operator's value on two operands (fval_emit_binary), with its checks. TOK is the operator's token kind
// (an assignment operator's is its arithmetic one's).
PASS_NOINLINE static void binary_value(const Machine* m, Node* n, uint32_t op, uint32_t tok, const Node* lhs, const Node* rhs)
{
    const CType* ct = m->ctypes;
    const FType lt = ft_decay(ct, lhs->type);
    const FType rt = ft_decay(ct, rhs->type);
    if (lt == FT_NONE || rt == FT_NONE || ft_is_unsupported(lt) || ft_is_unsupported(rt)) { node_refuse(n, R_TYPE); return; }
    const uint32_t lc = ft_operand_class(ct, lt);
    const uint32_t rc = ft_operand_class(ct, rt);
    const bool comparison = node_is_comparison(op);
    const bool l_imm = (lhs->vk & VK_IMM) != 0;
    const bool r_imm = (rhs->vk & VK_IMM) != 0;
    const bool evaluated = (n->aux & AUX_UNEVALUATED) == 0;
    // The operands C allows the operator, and two pointers to one type.
    {
        const uint32_t pair = lc * 4u + rc;
        const bool equality = op == N_EQ || op == N_NE;
        const bool lnull = lc == OC_INTEGER && l_imm && lhs->imm == 0 && (lhs->marks & MARK_NONLITERAL) == 0;
        const bool rnull = rc == OC_INTEGER && r_imm && rhs->imm == 0 && (rhs->marks & MARK_NONLITERAL) == 0;
        const bool null_pair = equality && ((lc == OC_POINTER && rnull) || (rc == OC_POINTER && lnull));
        if (((binary_refused[op] >> pair) & 1u) != 0 && !null_pair) { node_refuse(n, R_QUESTIONED); return; }
        if (pair == OC_POINTER * 5u && lt != rt && !pointer_pair_valid(m, tok, lt, rt)) { node_refuse(n, R_QUESTIONED); return; }
    }
    // A bit-field operand of a 64-bit type and 32 bits or fewer promotes to int in the full pipeline.
    if (((lhs->vk | rhs->vk) & VK_BITFIELD) != 0)
    {
        const bool l_long = (lhs->vk & VK_BITFIELD) != 0 && (lt & FT_SHAPE) == 0 && (lt & FT_SCALAR_MASK) - T_I64 <= 1u && (lhs->place >> 26) <= 32u;
        const bool r_long = (rhs->vk & VK_BITFIELD) != 0 && (rt & FT_SHAPE) == 0 && (rt & FT_SCALAR_MASK) - T_I64 <= 1u && (rhs->place >> 26) <= 32u;
        if (l_long || r_long) { node_refuse(n, R_BITFIELD); return; }
    }
    if (comparison)
    {
        // A constant against a narrower operand's range; two enums' values; an address, an array or a function against
        // a null constant; a float against a double constant; a self-comparison, a string's, a pointer sum's bounds.
        static const int32_t range_lo[32] = { [T_BOOL] = 0, [T_I8] = -128, [T_I16] = -32768 };
        static const int32_t range_hi[32] = { [T_BOOL] = 1, [T_I8] = 127, [T_U8] = 255, [T_I16] = 32767, [T_U16] = 65535 };
        static const uint8_t range_narrow[32] = { [T_BOOL] = 1, [T_I8] = 1, [T_U8] = 1, [T_I16] = 1, [T_U16] = 1 };
        const bool equality = op == N_EQ || op == N_NE;
        if (l_imm != r_imm)
        {
            const Node* constant = l_imm ? lhs : rhs;
            const Node* other = l_imm ? rhs : lhs;
            const FType ot = l_imm ? rt : lt;
            const bool flags = (other->vk & VK_FLAGS) != 0;
            const uint32_t kind = ot & FT_SCALAR_MASK;
            const bool narrow = flags || ((ot & FT_SHAPE) == 0 && range_narrow[kind] != 0);
            const int64_t lo = flags ? 0 : range_lo[kind];
            const int64_t hi = flags ? 1 : range_hi[kind];
            if (narrow && (constant->imm < lo || constant->imm > hi)) { node_refuse(n, R_QUESTIONED); return; }
        }
        {
            const bool l_enum_type = (lt & FT_SHAPE) == FT_COMPLEX && ct[lt & FT_CIDX_MASK].kind == C_ENUM;
            const bool r_enum_type = (rt & FT_SHAPE) == FT_COMPLEX && ct[rt & FT_CIDX_MASK].kind == C_ENUM;
            const uint32_t l_enum = l_enum_type ? (lt & FT_CIDX_MASK) : (lhs->lasting & LAST_ENUMERATOR) != 0 && l_imm ? lhs->place : 0u;
            const uint32_t r_enum = r_enum_type ? (rt & FT_CIDX_MASK) : (rhs->lasting & LAST_ENUMERATOR) != 0 && r_imm ? rhs->place : 0u;
            if (l_enum != 0 && r_enum != 0 && l_enum != r_enum) { node_refuse(n, R_QUESTIONED); return; }
        }
        if (equality && ((l_imm && lhs->imm == 0) || (r_imm && rhs->imm == 0)))
        {
            const bool l_nonnull = ft_is_array(lhs->type) || ft_is_func(lhs->type) || (lhs->vk & (VK_ADDR | VK_FUNC)) != 0;
            const bool r_nonnull = ft_is_array(rhs->type) || ft_is_func(rhs->type) || (rhs->vk & (VK_ADDR | VK_FUNC)) != 0;
            if ((l_nonnull && r_imm && rhs->imm == 0) || (r_nonnull && l_imm && lhs->imm == 0)) { node_refuse(n, R_QUESTIONED); return; }
        }
        if (equality && (((lhs->vk & VK_FIMM) != 0 && ft_is_f64(lt)) || ((rhs->vk & VK_FIMM) != 0 && ft_is_f64(rt))))
        {
            const bool l_float = (lt & FT_PLAIN) == T_F32 || (lhs->lasting & LAST_FLOAT_CAST) != 0;
            const bool r_float = (rt & FT_PLAIN) == T_F32 || (rhs->lasting & LAST_FLOAT_CAST) != 0;
            if (l_float || r_float) { node_refuse(n, R_CONSTANT); return; }
        }
        if (evaluated)
        {
            // What -Wtautological-compare and -Wstring-compare may report is refused where it may be one: two lvalues of
            // one type (a self-comparison's tokens aren't compared here), two arrays, a string literal against anything
            // but a null constant, and a relational pointer sum.
            const bool relational = op == N_LT || op == N_GT || op == N_LE || op == N_GE;
            const bool same_place = (lhs->vk & rhs->vk & VK_LVALUE) != 0 && lhs->type == rhs->type && ((lhs->vk ^ rhs->vk) & VK_OBJECT) == 0 &&
                                    lhs->place == rhs->place && !ft_is_float(lt);
            const bool arrays = ft_is_array(lhs->type) && ft_is_array(rhs->type);
            const bool strings = ((lhs->lasting & LAST_STRING) != 0 && !(r_imm && rhs->imm == 0)) || ((rhs->lasting & LAST_STRING) != 0 && !(l_imm && lhs->imm == 0));
            const bool sums = relational && ((lhs->top == K_PLUS && ft_is_ptr(lt)) || (rhs->top == K_PLUS && ft_is_ptr(rt)));
            if (same_place || arrays || strings || sums) { node_refuse(n, R_SYNTAX); return; }
        }
    }
    const bool lp = ft_is_ptr(lt);
    const bool rp = ft_is_ptr(rt);
    n->vk = 0;
    n->lasting = 0;
    if ((op == N_ADD || op == N_SUB) && (lp || rp))
    {
        if (op == N_SUB && lp && rp)
        {
            if (ft_incomplete(ct, ft_deref(ct, lt))) { node_refuse(n, R_QUESTIONED); }
            n->type = T_I64;
            return;
        }
        const FType pt = lp ? lt : rt;
        if (ft_incomplete(ct, ft_deref(ct, pt))) { node_refuse(n, R_QUESTIONED); }
        n->type = ft_unqual(pt);
        return;
    }
    if (comparison)
    {
        const FType common = (lp || rp) ? T_U64 : ft_usual(ct, lt, rt);
        n->type = T_I32;
        if (!ft_is_float(common) && l_imm && r_imm && evaluated)
        {
            const bool w64 = ft_size(ct, common) == 8u;
            const bool sgn = ft_is_signed(ct, common);
            const int64_t li = imm_convert(m, lhs->imm, common);
            const int64_t ri = imm_convert(m, rhs->imm, common);
            const uint64_t a = w64 ? (uint64_t)li : (uint32_t)li;
            const uint64_t b = w64 ? (uint64_t)ri : (uint32_t)ri;
            const int64_t sa = w64 ? li : (int64_t)(int32_t)li;
            const int64_t sb = w64 ? ri : (int64_t)(int32_t)ri;
            bool res = false;
            if (op == N_EQ) { res = a == b; }
            else if (op == N_NE) { res = a != b; }
            else if (op == N_LT) { res = sgn ? sa < sb : a < b; }
            else if (op == N_LE) { res = sgn ? sa <= sb : a <= b; }
            else if (op == N_GT) { res = sgn ? sa > sb : a > b; }
            else { res = sgn ? sa >= sb : a >= b; }
            n->vk = VK_IMM;
            n->imm = res;
        }
        else if (evaluated) { n->vk = VK_FLAGS; }
        return;
    }
    if (op == N_SHL || op == N_SHR)
    {
        const FType res_t = ft_promote(ct, lt);
        const uint32_t width = ft_is_i128(res_t) ? 128u : ft_size(ct, res_t) * 8u;
        n->type = res_t;
        if (r_imm && (rhs->imm < 0 || (uint64_t)rhs->imm >= width)) { node_refuse(n, R_QUESTIONED); return; }
        if (ft_is_i128(res_t)) { node_refuse(n, R_TYPE); return; }
        if (!evaluated) { return; }
        const bool w64 = ft_size(ct, res_t) == 8u;
        const bool sgn = ft_is_signed(ct, res_t);
        if (l_imm)
        {
            const int64_t li = imm_convert(m, lhs->imm, res_t);
            if (op == N_SHL && sgn && (w64 ? li < 0 : (int32_t)li < 0)) { node_refuse(n, R_QUESTIONED); return; }
            if (r_imm)
            {
                const uint32_t sh = (uint32_t)rhs->imm & (w64 ? 63u : 31u);
                const uint32_t type_bits = w64 ? 64u : 32u;
                const uint64_t shifted_out = sh == 0 ? 0u : (w64 ? (uint64_t)li : (uint32_t)li) >> (type_bits - sh);
                if (op == N_SHL && sgn && shifted_out != 0) { node_refuse(n, R_QUESTIONED); return; }
                uint64_t v = w64 ? (uint64_t)li : (uint32_t)li;
                if (op == N_SHL) { v = w64 ? (v << sh) : (uint32_t)(v << sh); }
                else if (sgn) { v = w64 ? (uint64_t)((int64_t)v >> sh) : (uint64_t)(int64_t)((int32_t)v >> sh); }
                else { v = w64 ? (v >> sh) : ((uint32_t)v >> sh); }
                n->vk = VK_IMM;
                n->imm = (int64_t)v;
                n->marks = (uint8_t)(MARK_NONLITERAL | (op == N_SHL ? MARK_SHIFTED : 0u));
            }
        }
        return;
    }
    const FType common = ft_usual(ct, lt, rt);
    n->type = common;
    if (!evaluated) { return; }
    if (ft_is_i128(common)) { node_refuse(n, R_TYPE); return; }
    if (ft_is_float(common)) { return; }
    const bool w64 = ft_size(ct, common) == 8u;
    const bool sgn = ft_is_signed(ct, common);
    if ((op == N_DIV || op == N_MOD) && r_imm && imm_convert(m, rhs->imm, common) == 0) { node_refuse(n, R_QUESTIONED); return; }
    if (l_imm && r_imm)
    {
        const int64_t li = imm_convert(m, lhs->imm, common);
        const int64_t ri = imm_convert(m, rhs->imm, common);
        if (sgn)
        {
            bool overflow = false;
            if (w64)
            {
                int64_t t = 0;
                overflow = (op == N_ADD && __builtin_add_overflow(li, ri, &t)) || (op == N_SUB && __builtin_sub_overflow(li, ri, &t)) ||
                           (op == N_MUL && __builtin_mul_overflow(li, ri, &t)) || ((op == N_DIV || op == N_MOD) && li == INT64_MIN && ri == -1);
            }
            else
            {
                int32_t t = 0;
                const int32_t l32 = (int32_t)li;
                const int32_t r32 = (int32_t)ri;
                overflow = (op == N_ADD && __builtin_add_overflow(l32, r32, &t)) || (op == N_SUB && __builtin_sub_overflow(l32, r32, &t)) ||
                           (op == N_MUL && __builtin_mul_overflow(l32, r32, &t)) || ((op == N_DIV || op == N_MOD) && l32 == INT32_MIN && r32 == -1);
            }
            if (overflow) { node_refuse(n, R_QUESTIONED); return; }
        }
        const uint64_t a = w64 ? (uint64_t)li : (uint32_t)li;
        const uint64_t b = w64 ? (uint64_t)ri : (uint32_t)ri;
        uint64_t r = 0;
        if (op == N_ADD) { r = a + b; }
        else if (op == N_SUB) { r = a - b; }
        else if (op == N_MUL) { r = a * b; }
        else if (op == N_AND) { r = a & b; }
        else if (op == N_OR) { r = a | b; }
        else if (op == N_XOR) { r = a ^ b; }
        else if (op == N_DIV) { r = sgn ? (w64 ? (uint64_t)(li / ri) : (uint64_t)(int64_t)((int32_t)li / (int32_t)ri)) : a / b; }
        else if (op == N_MOD) { r = sgn ? (w64 ? (uint64_t)(li % ri) : (uint64_t)(int64_t)((int32_t)li % (int32_t)ri)) : a % b; }
        if (!w64) { r = sgn ? (uint64_t)(int64_t)(int32_t)r : (uint32_t)r; }
        n->vk = VK_IMM;
        n->imm = (int64_t)r;
    }
}

// A store of RHS into an lvalue of LHS_TYPE (fval_store's checks): the conversion's, and a constant into a bit-field.
PASS_NOINLINE static void store_check(const Machine* m, Node* n, FType lhs_type, const Node* lhs, const Node* rhs)
{
    if (ft_is_unsupported(lhs_type) || ft_is_unsupported(rhs->type)) { node_refuse(n, R_TYPE); return; }
    const uint8_t why = conversion_check(m, lhs_type, rhs);
    if (why != 0) { node_refuse(n, why); }
    if (lhs != NULL && (lhs->vk & VK_BITFIELD) != 0 && ((rhs->vk & VK_IMM) != 0 || (rhs->marks & MARK_CONST_ARMS) != 0))
    {
        const FType st = ft_decay(m->ctypes, rhs->type);
        const bool imm = (rhs->vk & VK_IMM) != 0;
        const bool unsigned64 = imm && ft_size(m->ctypes, st) == 8u && !ft_is_signed(m->ctypes, st);
        bool quiet = imm || (rhs->place & 3u) == ARMS_BITS;
        if (quiet)
        {
            const uint32_t bits = imm ? value_bits(rhs->imm, unsigned64) : (rhs->place >> 2);
            // (A bit-field's signedness is its type's here; the member's slot holds its width.)
            quiet = int_bits_quiet(bits, lhs->place >> 26, ft_is_signed(m->ctypes, lhs->type), ft_is_signed(m->ctypes, st));
        }
        if (!quiet) { node_refuse(n, R_BITFIELD); }
    }
    if (ft_is_i128(lhs_type)) { node_refuse(n, R_TYPE); }
}

static inline bool discard_quiet(const Node* v)
{
    const bool effect = (v->marks & MARK_EFFECT) != 0;
    const bool volatile_read = (v->vk & VK_LVALUE) != 0 && (v->type & FT_VOL) != 0;
    return (effect || volatile_read) && (v->marks & MARK_UNUSED_RESULT) == 0;
}

// One record's value from its operands'.
PASS_NOINLINE static void sweep_node(const Machine* m, Node* nodes, uint32_t i)
{
    const CType* ct = m->ctypes;
    Node* n = nodes + i;
    const uint32_t op = n->op;
    if (op <= N_ALIGNOF_T) { return; }
    const Node* r = n - 1;
    const bool evaluated = (n->aux & AUX_UNEVALUATED) == 0;
    const uint32_t tok = m->kinds[n->tok];
    n->marks = 0;
    n->top = 0;
    n->vk = 0;
    n->lasting = 0;
    n->imm = 0;
    if (r->refuse != 0) { n->refuse = r->refuse; }
    switch (op)
    {
        case N_DOT:
        case N_ARROW:
        {
            FType rec_t = r->type;
            if (op == N_ARROW)
            {
                rec_t = ft_decay(ct, rec_t);
                if (rec_t == FT_NONE || !ft_is_ptr(rec_t)) { node_refuse(n, R_QUESTIONED); break; }
                rec_t = ft_deref(ct, rec_t);
            }
            if (!ft_is_record(rec_t)) { node_refuse(n, R_QUESTIONED); break; }
            const MemberSlot* slot = member_find(m, rec_t & FT_CIDX_MASK, m->data[n->tok + 1u]);
            if (slot == NULL) { node_refuse(n, R_QUESTIONED); break; }
            n->type = slot->type;
            n->place = slot->offset;
            if (op == N_ARROW)
            {
                n->vk = (uint8_t)(VK_LVALUE | ((slot->offset & MEMBER_BITFIELD) != 0 ? VK_BITFIELD : 0u));
                n->lasting = (uint8_t)((slot->offset & MEMBER_UNALIGNED) != 0 ? LAST_UNALIGNED : 0u);
            }
            else
            {
                // A member of an object is the object's kind of value, with its marks.
                n->vk = (uint8_t)((r->vk & (VK_LVALUE | VK_OBJECT)) | ((slot->offset & MEMBER_BITFIELD) != 0 ? (VK_BITFIELD | VK_LVALUE) : 0u));
                n->marks = r->marks;
                n->top = r->top;
                n->lasting = (uint8_t)((r->lasting & ~LAST_ENUMERATOR) | ((slot->offset & MEMBER_UNALIGNED) != 0 ? LAST_UNALIGNED : 0u));
            }
        } break;
        case N_SUBSCRIPT:
        {
            const Node* base = n - n->left;
            const Node* index = r;
            if (base->refuse != 0) { node_refuse(n, base->refuse); }
            bool reversed = false;
            FType bt = ft_decay(ct, base->type);
            const FType it = ft_decay(ct, index->type);
            if (bt == FT_NONE || it == FT_NONE) { node_refuse(n, R_TYPE); break; }
            if (!ft_is_ptr(bt) && ft_is_ptr(it)) { const Node* swap = base; base = index; index = swap; bt = it; reversed = true; }
            if (!ft_is_ptr(bt)) { node_refuse(n, R_QUESTIONED); break; }
            const FType elem = ft_deref(ct, bt);
            if (ft_incomplete(ct, elem) || ft_is_void(elem) || ft_operand_class(ct, index->type) != OC_INTEGER) { node_refuse(n, R_QUESTIONED); break; }
            n->type = elem;
            n->vk = VK_LVALUE;
            if (evaluated && (index->vk & VK_IMM) != 0)
            {
                if (ft_is_array(base->type) && !reversed)
                {
                    const CType* at = ct + (base->type & FT_CIDX_MASK);
                    // A constant index past a complete array's bounds: the generator's tokens' look is not made here.
                    if (at->complete != 0 && (uint64_t)index->imm >= (uint64_t)at->count) { node_refuse(n, R_CONSTANT); }
                    if ((base->vk & VK_OBJECT) != 0) { n->vk |= VK_OBJECT; }
                }
            }
        } break;
        case N_CALL:
        {
            const Node* callee = n - n->left;
            if (callee->refuse != 0) { node_refuse(n, callee->refuse); }
            FType ft = callee->type;
            if (ft_is_ptr(ft)) { ft = ft_deref(ct, ft); }
            if (!ft_is_func(ft)) { node_refuse(n, R_QUESTIONED); break; }
            const CType* fn = ct + (ft & FT_CIDX_MASK);
            const FType ret_t = ft_unqual(fn->inner);
            n->type = ret_t;
            if (ft_is_unsupported(ret_t)) { node_refuse(n, R_TYPE); }
            // A nonnull function's, a library's checked by its name, a format's: the generator's own look.
            if ((callee->marks & MARK_NONNULL) != 0) { node_refuse(n, R_LIBCALL); }
            const uint32_t argc = n->argc;
            {
                const bool oldstyle = fn->is_oldstyle != 0;
                const bool variadic = fn->is_variadic != 0;
                const bool count_bad = !oldstyle && ((!variadic && argc != fn->count) || (variadic && argc < fn->count));
                if (count_bad || (oldstyle && argc != 0)) { node_refuse(n, R_QUESTIONED); break; }
            }
            if (ft_is_record(ret_t) && ct[ret_t & FT_CIDX_MASK].is_variadic != 0) { node_refuse(n, R_TYPE); }
            n->marks = (uint8_t)((callee->marks & MARK_UNUSED_RESULT) | ((callee->marks & MARK_PURE) == 0 ? MARK_EFFECT : 0u));
        } break;
        case N_ARG:
        {
            // An argument converts to its parameter's type, or is promoted past the parameters; its value is its own.
            const Node* callee = n - n->left;
            n->type = r->type;
            n->vk = r->vk;
            n->marks = r->marks;
            n->top = r->top;
            n->lasting = r->lasting;
            n->imm = r->imm;
            n->place = r->place;
            if (callee->refuse != 0) { node_refuse(n, callee->refuse); }
            FType ft = callee->type;
            if (ft_is_ptr(ft)) { ft = ft_deref(ct, ft); }
            if (!ft_is_func(ft)) { node_refuse(n, R_QUESTIONED); break; }
            const CType* fn = ct + (ft & FT_CIDX_MASK);
            const uint32_t index = n->argc;
            if (index == 255u) { node_refuse(n, R_LIMIT); break; }
            if (index < fn->count)
            {
                const FType pt = ft_unqual(m->param_types[fn->start + index]);
                const uint8_t why = conversion_check(m, pt, r);
                if (why != 0) { node_refuse(n, why); }
                if (ft_is_unsupported(pt) || ft_is_unsupported(r->type)) { node_refuse(n, R_TYPE); }
            }
            else if (ft_is_void(r->type) || ft_is_unsupported(r->type) || ft_is_i128(r->type)) { node_refuse(n, R_QUESTIONED); }
        } break;
        case N_POSTINC:
        case N_POSTDEC:
        case N_PREINC:
        case N_PREDEC:
        {
            if ((r->vk & VK_LVALUE) == 0 || ft_is_const(r->type)) { node_refuse(n, R_QUESTIONED); break; }
            const FType t = ft_unqual(r->type);
            const uint32_t cls = ft_operand_class(ct, t);
            if (cls == OC_OTHER || (cls == OC_POINTER && ft_incomplete(ct, ft_deref(ct, t))) || !evaluated) { node_refuse(n, R_QUESTIONED); break; }
            if (ft_is_i128(t) || (r->vk & VK_BITFIELD) != 0) { node_refuse(n, R_BITFIELD); }
            n->type = t;
            n->marks = MARK_EFFECT;
        } break;
        case N_PLUS1:
        case N_MINUS1:
        case N_TILDE:
        {
            const uint32_t cls = ft_operand_class(ct, r->type);
            if (cls == OC_OTHER || cls == OC_POINTER || (op == N_TILDE && cls != OC_INTEGER)) { node_refuse(n, R_QUESTIONED); break; }
            const FType pt = ft_is_float(r->type) && op != N_TILDE ? ft_unqual(r->type) : ft_promote(ct, r->type);
            n->type = pt;
            if (ft_is_i128(pt)) { node_refuse(n, R_TYPE); break; }
            if (op == N_PLUS1)
            {
                n->vk = (uint8_t)(r->vk & (VK_IMM | VK_FIMM | VK_FLAGS));
                n->marks = MARK_NONLITERAL;
                n->imm = r->imm;
                if ((r->vk & VK_IMM) != 0) { n->imm = imm_convert(m, r->imm, pt); }
            }
            else if (evaluated && (r->vk & VK_FIMM) != 0 && op == N_MINUS1)
            {
                n->vk = VK_FIMM;
                n->marks = MARK_NONLITERAL;
                n->imm = r->imm ^ (ft_is_f64(pt) ? (int64_t)UINT64_C(0x8000000000000000) : (int64_t)UINT32_C(0x80000000));
            }
            else if (evaluated && (r->vk & VK_IMM) != 0)
            {
                const bool w64 = ft_size(ct, pt) == 8u;
                const bool sgn = ft_is_signed(ct, pt);
                const int64_t v = imm_convert(m, r->imm, pt);
                n->vk = VK_IMM;
                n->marks = MARK_NONLITERAL;
                if (op == N_MINUS1)
                {
                    if (sgn && (w64 ? v == INT64_MIN : (int32_t)v == INT32_MIN)) { node_refuse(n, R_QUESTIONED); break; }
                    n->imm = w64 ? (int64_t)(UINT64_C(0) - (uint64_t)v) : (sgn ? (int64_t)(-(int32_t)v) : (int64_t)(uint64_t)(-(uint32_t)v));
                }
                else
                {
                    n->imm = w64 ? ~v : (sgn ? (int64_t)(~(int32_t)v) : (int64_t)(uint64_t)(~(uint32_t)v));
                }
            }
        } break;
        case N_BANG:
        {
            const uint32_t cls = ft_operand_class(ct, r->type);
            if (cls == OC_OTHER || !condition_quiet(m, r)) { node_refuse(n, R_QUESTIONED); break; }
            n->type = T_I32;
            n->top = K_BANG;
            if (!evaluated) { break; }
            if ((r->vk & VK_FLAGS) != 0) { n->vk = VK_FLAGS; n->marks = MARK_NONLITERAL; }
            else if ((r->vk & VK_IMM) != 0) { n->vk = VK_IMM; n->imm = r->imm == 0; n->marks = MARK_NONLITERAL; }
            else if (ft_is_float(ft_decay(ct, r->type))) { n->vk = VK_FLAGS; }
            else { n->vk = VK_FLAGS; }
        } break;
        case N_DEREF:
        {
            const FType dt = ft_decay(ct, r->type);
            if (dt == FT_NONE || !ft_is_ptr(dt)) { node_refuse(n, R_QUESTIONED); break; }
            const FType elem = ft_deref(ct, dt);
            if (ft_is_void(elem) && evaluated && (n->aux & AUX_UNDER_ADDR) == 0) { node_refuse(n, R_QUESTIONED); break; }
            n->type = elem;
            if (evaluated && (r->vk & VK_IMM) != 0 && r->imm == 0 && (elem & FT_VOL) == 0) { node_refuse(n, R_QUESTIONED); break; }
            if (ft_is_func(elem))
            {
                // `(*f)` of a function by name is the function; of a pointer, its target, no lvalue.
                if ((r->vk & VK_FUNC) != 0 && evaluated) { n->vk = VK_FUNC; n->marks = MARK_NONLITERAL; }
            }
            else { n->vk = VK_LVALUE; }
        } break;
        case N_ADDR:
        {
            if ((r->vk & VK_BITFIELD) != 0 || (r->lasting & LAST_UNALIGNED) != 0 || (r->marks & MARK_REGISTER) != 0) { node_refuse(n, R_QUESTIONED); break; }
            const FType pt = ft_make_ptr(r->type);
            if (pt == FT_NONE) { node_refuse(n, R_TYPE); break; }
            n->type = pt;
            n->marks = MARK_NONLITERAL;
            // An object's address (a local's or a global's lvalue, a function's name) is never null.
            if ((r->vk & VK_OBJECT) != 0 || (r->vk & VK_FUNC) != 0) { n->vk = VK_ADDR; }
            else { n->marks = 0; }
        } break;
        case N_CAST:
        {
            const FType to = n->type;
            const uint32_t from_class = ft_operand_class(ct, r->type);
            const uint32_t to_class = ft_operand_class(ct, to);
            const bool to_void = ft_is_void(to);
            const uint32_t pair = from_class * 4u + to_class;
            if (((UINT32_C(0x0537) >> pair) & 1u) == 0 && !to_void) { node_refuse(n, R_QUESTIONED); break; }
            // A pointer to a smaller integer, or a smaller integer that is no constant to a pointer.
            if (pair == 8u && !ft_is_bool(to) && ft_size(ct, to) < 8u) { node_refuse(n, R_QUESTIONED); break; }
            if (pair == 2u && (r->vk & VK_IMM) == 0 && ft_size(ct, r->type) < 8u) { node_refuse(n, R_QUESTIONED); break; }
            if (ft_is_unsupported(to) || ft_is_unsupported(r->type)) { node_refuse(n, R_TYPE); break; }
            const bool from_float = (r->type & FT_PLAIN) == T_F32;
            n->vk = (uint8_t)(r->vk & (VK_IMM | VK_FIMM | VK_FLAGS | VK_ADDR | VK_FUNC));
            n->imm = r->imm;
            n->place = r->place;
            value_convert(m, n, r, to);
            // (A value that changes its representation is the conversion's own: no flag value, address or function.)
            if (ft_codegen(ft_unqual(ft_decay(ct, r->type))) != ft_codegen(ft_unqual(to)) || ft_is_array(r->type) || ft_is_func(r->type))
            {
                if (evaluated) { n->vk &= (uint8_t)(VK_IMM | VK_FIMM); }
            }
            if (!evaluated && ft_codegen(ft_unqual(ft_decay(ct, r->type))) != ft_codegen(ft_unqual(to))) { n->vk &= (uint8_t)~(VK_IMM | VK_FIMM); }
            n->lasting = (uint8_t)((from_float && (to & FT_PLAIN) == T_F64 ? LAST_FLOAT_CAST : 0u) | (r->lasting & (LAST_STRING | LAST_ENUMERATOR)));
            n->marks = (uint8_t)(to_void ? (MARK_EFFECT | (r->marks & MARK_UNUSED_RESULT)) : MARK_NONLITERAL);
        } break;
        case N_SIZEOF_E:
        {
            // sizeof of an expression in parentheses is asked whether an array decays under an operator there, and of
            // an array parameter in a function that has one: the generator's own looks at the tokens.
            if (ft_incomplete(ct, r->type) || (r->vk & VK_BITFIELD) != 0) { node_refuse(n, R_QUESTIONED); break; }
            if (m->kinds[n->tok + 1u] == K_LPAREN && r->op >= N_MUL && r->op <= N_COMMA && (r->aux & AUX_PAREN) != 0) { node_refuse(n, R_SYNTAX); }
            if (r->op == N_IDENT && (r->vk & VK_IMM) == 0 && ((uint32_t)m->tokfact[r->tok - m->begin].value & MISC_ARRAY_PARAM) != 0) { node_refuse(n, R_SYNTAX); }
            n->type = T_U64;
            n->vk = VK_IMM;
            n->imm = (int64_t)ft_size(ct, r->type);
            n->marks = MARK_NONLITERAL;
            n->lasting = (uint8_t)(ft_is_ptr(r->type) ? LAST_SIZEOF_POINTER : 0u);
        } break;
        case N_COND:
        {
            if (!condition_quiet(m, r)) { node_refuse(n, R_QUESTIONED); }
            n->type = r->type;
            n->vk = r->vk;
            n->imm = r->imm;
        } break;
        case N_TERNARY:
        {
            const Node* else_v = r;
            const Node* then_v = n - n->left;
            const Node* cond = n - n->left2;
            if (then_v->refuse != 0) { node_refuse(n, then_v->refuse); }
            if (cond->refuse != 0) { node_refuse(n, cond->refuse); }
            const FType then_t = ft_decay(ct, then_v->type);
            const FType else_t = ft_decay(ct, else_v->type);
            if (then_t == FT_NONE || else_t == FT_NONE) { node_refuse(n, R_TYPE); break; }
            Arm arms = arms_merge(arm_of(m, then_v), arm_of(m, else_v));
            FType common = T_VOID;
            if (ft_is_void(then_t) || ft_is_void(else_t)) { common = T_VOID; }
            else if (ft_is_record(then_t)) { common = then_t; }
            else if (ft_is_ptr(then_t) && ft_is_ptr(else_t))
            {
                if (then_t != else_t && !pointer_pair_valid(m, K_QUESTION, then_t, else_t)) { node_refuse(n, R_QUESTIONED); break; }
                common = ft_is_void(ft_deref(ct, then_t)) ? else_t : then_t;
            }
            else if (ft_is_ptr(then_t)) { common = then_t; }
            else if (ft_is_ptr(else_t)) { common = else_t; }
            else { common = ft_usual(ct, then_t, else_t); }
            if (ft_is_ptr(common))
            {
                if (arms.kind != ARMS_NONE && arms.not_null_literal != 0) { node_refuse(n, R_QUESTIONED); break; }
                arms.kind = ARMS_NONE;
            }
            if (ft_is_unsupported(common) || ft_is_i128(common)) { node_refuse(n, R_TYPE); }
            n->type = common;
            n->marks = (uint8_t)(((then_v->marks | else_v->marks) & MARK_EFFECT) | (arms.kind != ARMS_NONE ? MARK_CONST_ARMS : 0u));
            n->place = (uint32_t)arms.kind | ((uint32_t)arms.value << 2);
            if (ft_is_record(common)) { n->marks &= MARK_EFFECT; }
            // A constant condition's dead arm is checked without code, which the records' values don't model.
            if ((cond->vk & VK_IMM) != 0 && evaluated) { node_refuse(n, R_CONSTANT); }
        } break;
        case N_LAND:
        case N_LOR:
        {
            const Node* lhs = n - n->left;
            if (lhs->refuse != 0) { node_refuse(n, lhs->refuse); }
            if (!condition_quiet(m, lhs) || !condition_quiet(m, r)) { node_refuse(n, R_QUESTIONED); break; }
            if ((r->vk & VK_IMM) != 0 && ft_operand_class(ct, r->type) == OC_INTEGER && !ft_is_bool(r->type) && (uint64_t)r->imm > 1u) { node_refuse(n, R_QUESTIONED); break; }
            if (!ft_is_scalar(ft_decay(ct, r->type)) || !ft_is_scalar(ft_decay(ct, lhs->type))) { node_refuse(n, R_QUESTIONED); break; }
            // A constant left side decides the value, and the right side is then checked without code.
            if ((lhs->vk & VK_IMM) != 0 && evaluated) { node_refuse(n, R_CONSTANT); }
            n->type = T_I32;
            n->marks = (uint8_t)(r->marks & MARK_EFFECT);
        } break;
        case N_COMMA:
        {
            const Node* lhs = n - n->left;
            if (lhs->refuse != 0) { node_refuse(n, lhs->refuse); }
            if (evaluated && !discard_quiet(lhs)) { node_refuse(n, R_QUESTIONED); break; }
            n->type = r->type;
            n->vk = r->vk;
            n->marks = r->marks;
            n->top = r->top;
            n->lasting = r->lasting;
            n->imm = r->imm;
            n->place = r->place;
        } break;
        case N_ASSIGN:
        {
            const Node* lhs = n - n->left;
            if (lhs->refuse != 0) { node_refuse(n, lhs->refuse); }
            const bool record_const = (lhs->type & FT_SHAPE) == FT_COMPLEX && ct[lhs->type & FT_CIDX_MASK].has_const_mbr != 0;
            if ((lhs->vk & VK_LVALUE) == 0 || ft_is_const(lhs->type) || record_const || !evaluated) { node_refuse(n, R_QUESTIONED); break; }
            store_check(m, n, lhs->type, lhs, r);
            n->type = ft_unqual(lhs->type);
            n->marks = MARK_EFFECT;
            n->top = K_ASSIGN;
        } break;
        default:
        {
            const Node* lhs = n - n->left;
            if (lhs->refuse != 0) { node_refuse(n, lhs->refuse); }
            if (op >= N_ADD_ASSIGN && op <= N_SHR_ASSIGN)
            {
                static const uint8_t arithmetic[N_COUNT] = {
                    [N_ADD_ASSIGN] = N_ADD, [N_SUB_ASSIGN] = N_SUB, [N_MUL_ASSIGN] = N_MUL, [N_DIV_ASSIGN] = N_DIV, [N_MOD_ASSIGN] = N_MOD, [N_AND_ASSIGN] = N_AND,
                    [N_OR_ASSIGN] = N_OR, [N_XOR_ASSIGN] = N_XOR, [N_SHL_ASSIGN] = N_SHL, [N_SHR_ASSIGN] = N_SHR,
                };
                static const uint8_t arithmetic_token[N_COUNT] = {
                    [N_ADD_ASSIGN] = K_PLUS, [N_SUB_ASSIGN] = K_MINUS, [N_MUL_ASSIGN] = K_STAR, [N_DIV_ASSIGN] = K_SLASH, [N_MOD_ASSIGN] = K_PERCENT,
                    [N_AND_ASSIGN] = K_AMP, [N_OR_ASSIGN] = K_PIPE, [N_XOR_ASSIGN] = K_CARET, [N_SHL_ASSIGN] = K_LSHIFT, [N_SHR_ASSIGN] = K_RSHIFT,
                };
                if ((lhs->vk & VK_LVALUE) == 0 || ft_is_const(lhs->type) || !evaluated) { node_refuse(n, R_QUESTIONED); break; }
                // The old value under the arithmetic operator, then the result's store.
                Node old = *lhs;
                old.type = ft_unqual(lhs->type);
                old.vk = (uint8_t)(lhs->vk & VK_BITFIELD);
                old.marks = 0;
                old.top = 0;
                old.lasting = 0;
                Node result = *n;
                binary_value(m, &result, arithmetic[op], arithmetic_token[op], &old, r);
                if (result.refuse != 0) { node_refuse(n, result.refuse); }
                result.marks = 0;
                result.top = 0;
                store_check(m, n, lhs->type, lhs, &result);
                if (((lhs->vk | r->vk) & VK_BITFIELD) != 0) { node_refuse(n, R_BITFIELD); }
                n->type = ft_unqual(lhs->type);
                n->vk = 0;
                n->imm = 0;
                n->marks = MARK_EFFECT;
                n->top = (uint8_t)tok;
            }
            else
            {
                // An operand whose own operator C's precedence would question, and a `+` of a string or character literal.
                const uint32_t lclass = precedence_class[lhs->top & 127u];
                const uint32_t rclass = precedence_class[r->top & 127u];
                if ((((lclass | rclass) & precedence_any[tok & 127u]) | (lclass & precedence_left[tok & 127u])) != 0) { node_refuse(n, R_SYNTAX); break; }
                if (op == N_ADD && (lhs->top == K_STR_LIT || lhs->top == K_CHAR_LIT || r->top == K_STR_LIT || r->top == K_CHAR_LIT)) { node_refuse(n, R_SYNTAX); break; }
                // A divisor that may fold to zero through a const object is looked at where its first token may start one.
                if (op == N_DIV || op == N_MOD)
                {
                    const uint32_t first = m->kinds[n->tok + 1u];
                    const LeafFact divisor = m->tokfact[n->tok + 1u - m->begin];
                    const bool folds = first == K_IDENT && (divisor.lasting & LAST_ENUMERATOR) == 0 && (((uint32_t)divisor.value >> MISC_FOLD_SH) & 3u) == 1u;
                    if (evaluated && (first == K_LPAREN || first == K_STAR || first == K_AMP || first == K_KW_EXTENSION || folds)) { node_refuse(n, R_SYNTAX); break; }
                }
                binary_value(m, n, op, tok, lhs, r);
                n->marks = (uint8_t)(MARK_NONLITERAL | (n->marks & MARK_SHIFTED));
                n->top = (uint8_t)tok;
            }
        } break;
    }
    if ((n->aux & AUX_PAREN) != 0) { n->top = 0; }
}

// What an expression's sweep keeps for its context: the variables modified by name, and an address taken.
typedef struct SweepTrack SweepTrack;
struct SweepTrack
{
    uint32_t modified[4];
    uint32_t modifications;
    bool last;        // the last modification found is the expression's last operator
    bool address;
};

static inline void track_modification(const Machine* m, SweepTrack* t, const Node* target, bool is_root)
{
    if (target->op == N_IDENT)
    {
        if (t->modifications < 4u) { t->modified[t->modifications] = m->data[target->tok]; }
        t->modifications += 1u;
        t->last = is_root;
    }
}

// What a swept operator's record adds to its expression's track.
static inline void track_node(const Machine* m, SweepTrack* t, const Node* n, bool is_root)
{
    const uint32_t op = n->op;
    const bool step = op == N_POSTINC || op == N_POSTDEC || op == N_PREINC || op == N_PREDEC;
    const bool assign = op >= N_ASSIGN && op <= N_SHR_ASSIGN;
    if (step || assign) { track_modification(m, t, assign ? n - n->left : n - 1, is_root); }
    if (op == N_ADDR) { t->address = t->address || ((n - 1)->vk & VK_OBJECT) == 0 || (n->vk == VK_ADDR && (n - 1)->op != N_STR); }
}

// Whether conversion_check(m, DST_T, SRC) is R_NONE by its first exits, with no table read: the source's own type, two
// plain scalars with no constant between them, a small integer constant into an integer, a null constant into a pointer.
static inline bool conversion_plain(FType dst_t, const Node* src)
{
    const FType dt = ft_unqual(dst_t);
    const FType st = src->type;
    const bool decays = ft_is_array(st) || ft_is_func(st);
    const bool imm = (src->vk & VK_IMM) != 0;
    const bool constant = (src->vk & (VK_IMM | VK_FIMM)) != 0 || (src->marks & MARK_CONST_ARMS) != 0;
    const uint32_t dkind = dt & FT_SCALAR_MASK;
    const uint32_t skind = st & FT_SCALAR_MASK;
    const bool scalars = ((dt | st) & FT_SHAPE) == 0;
    const bool small_integer = imm && scalars && (uint64_t)src->imm + 128u < 256u && dkind - T_I8 <= T_U64 - T_I8 && skind - T_BOOL <= T_U64 - T_BOOL &&
                               (skind != T_U64 || src->imm >= 0) && (src->marks & MARK_CONST_ARMS) == 0;
    const bool quiet_scalars = scalars && !constant && dkind != T_BOOL && dkind != T_VOID && skind != T_VOID;
    const bool null_pointer = imm && (dt & FT_PTR_MASK) != 0 && (st & FT_SHAPE) == 0 && skind - T_BOOL <= T_U64 - T_BOOL && src->imm == 0 &&
                              (src->marks & (MARK_NONLITERAL | MARK_CONST_ARMS)) == 0;
    return !decays && (dt == ft_unqual(st) || small_integer || quiet_scalars || null_pointer);
}

// The modifications of variables by name that -Wunsequenced would look at: one that is the expression's last operator
// is quiet; others are where each modified name stands once among the expression's tokens and none is modified twice.
PASS_NOINLINE static bool sequence_questioned(const Machine* m, const Expr* x, const SweepTrack* track)
{
    const uint32_t modifications = track->modifications;
    bool questioned = false;
    if (modifications != 0 && !(modifications == 1u && track->last))
    {
        bool once = modifications <= 4u;
        for (uint32_t k = 0; k < modifications && k < 4u && once; k += 1)
        {
            uint32_t named = 0;
            for (uint32_t p = x->start; p < x->end; p += 1) { named += m->kinds[p] == K_IDENT && m->data[p] == track->modified[k]; }
            once = named == 1u;
            for (uint32_t earlier = 0; earlier < k; earlier += 1) { once = once && track->modified[earlier] != track->modified[k]; }
        }
        questioned = !once;
    }
    return questioned;
}

// An expression's context after its records, none of them refused: a discarded value, a condition, a store's or a
// return's conversion. ADDRESS: an address its records take (a return's look).
static inline uint8_t context_check(const Machine* m, const Expr* x, const Node* root, bool address)
{
    uint8_t why = 0;
    if (x->context == CTX_BRANCH)
    {
        if (root->top == K_ASSIGN) { why = R_SYNTAX; }
        else if (!condition_quiet(m, root)) { why = R_QUESTIONED; }
        else if (m->kinds[x->start] == K_LPAREN && m->data[x->start] == 0 && (root->aux & AUX_PAREN) != 0 && root->op == N_EQ && x->end > x->start + 2u)
        {
            // A comparison for equality in parentheses of its own, whose left operand may be a modifiable lvalue
            // (-Wparentheses-equality): a name of an object that is no array and not const, a member, an element.
            uint32_t depth = 0;
            uint32_t p = x->start;
            do
            {
                depth += m->kinds[p] == K_LPAREN;
                depth -= m->kinds[p] == K_RPAREN;
                p += 1u;
            } while (depth != 0 && p < x->end);
            const Node* left = root - root->left;
            const bool named_rvalue = left->op == N_IDENT && ((left->vk & VK_LVALUE) == 0 || ft_is_array(left->type) || ft_is_const(left->type));
            const bool path = (left->op == N_IDENT && !named_rvalue) || left->op == N_DOT || left->op == N_ARROW || left->op == N_SUBSCRIPT;
            if (p == x->end && path) { why = R_SYNTAX; }
        }
    }
    else if (x->context == CTX_DISCARD)
    {
        if ((root->marks & (MARK_EFFECT | MARK_UNUSED_RESULT)) != MARK_EFFECT && !discard_quiet(root)) { why = R_QUESTIONED; }
    }
    else if (x->context == CTX_STORE)
    {
        if (ft_is_unsupported(x->target) || ft_is_unsupported(root->type) || ft_is_i128(x->target)) { why = R_TYPE; }
        else if (!conversion_plain(x->target, root)) { why = conversion_check(m, x->target, root); }
    }
    else if (x->context == CTX_RETURN)
    {
        // A stack array a return returns whole, and a stack object's address a return's value carries: the generator's
        // own looks at the tokens.
        if (ft_is_array(root->type) && root->op != N_STR) { why = R_SYNTAX; }
        else if (address) { why = R_SYNTAX; }
        else if (ft_is_void(x->target) && !ft_is_void(root->type)) { why = R_QUESTIONED; }
        else if (!conversion_plain(x->target, root)) { why = conversion_check(m, x->target, root); }
    }
    else if (x->context == CTX_SWITCH)
    {
        // A controlling expression with a boolean value (-Wswitch-bool): its type, or an operator that makes one.
        const bool boolean = ft_is_bool(root->type) || node_is_comparison(root->op) || root->op == N_LAND || root->op == N_LOR || root->op == N_BANG ||
                             root->op == N_TERNARY || root->op == N_COMMA || root->op == N_CAST;
        if (boolean || ft_operand_class(m->ctypes, root->type) != OC_INTEGER) { why = R_QUESTIONED; }
        else { why = conversion_check(m, ft_promote(m->ctypes, root->type), root); }
    }
    return why;
}

static uint8_t sweep_context(Machine* m, const Expr* x, const Node* nodes, uint8_t why, const SweepTrack* track)
{
    if (why == 0 && sequence_questioned(m, x, track)) { why = R_SEQUENCE; }
    if (why == 0) { why = context_check(m, x, nodes + x->count - 1u, track->address); }
    return why;
}

// An expression's records swept one by one, the leaves' among them (the reference path's), then its context. An
// expression is refused where any of its records is.
PASS_NOINLINE static void sweep_expr(Machine* m, Expr* x)
{
    Node* nodes = m->nodes + x->first;
    if (x->count == 0) { return; }
    SweepTrack track = { 0 };
    uint8_t why = 0;
    for (uint32_t i = 0; i < x->count && why == 0; i += 1)
    {
        Node* n = nodes + i;
        if ((n->aux & AUX_PAREN) != 0 && n->op <= N_ALIGNOF_T) { n->top = 0; }
        sweep_node(m, nodes, i);
        why = n->refuse;
        track_node(m, &track, n, i + 1u == x->count);
    }
    x->refuse = sweep_context(m, x, nodes, why, &track);
}

static void sweep_body(Machine* m)
{
    for (uint32_t e = 0; e < m->expr_count; e += 1)
    {
        Expr* x = m->exprs + e;
        if (x->refuse == 0) { sweep_expr(m, x); }
        if (x->refuse != 0 && m->units[x->unit].refuse == 0) { m->units[x->unit].refuse = x->refuse; }
    }
}

#endif
