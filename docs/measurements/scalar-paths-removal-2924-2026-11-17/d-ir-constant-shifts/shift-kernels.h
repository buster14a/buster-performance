// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

typedef struct { uint64_t words[8]; } IrSimdValue;

enum { IR_SHL = 0, IR_LSHR, IR_ASHR, IR_VCMP, BUSTER_IR_OPTIMIZE_BATCH = 16 };

static uint64_t ir_simd_lane_read(const IrSimdValue* value, uint32_t bits, uint32_t lane)
{
    const uint32_t first = lane * bits;
    const uint64_t word = value->words[first / 64] >> (first % 64);
    const uint64_t result = bits == 64 ? word : word & ((UINT64_C(1) << bits) - 1);
    return result;
}

static void ir_simd_lane_write(IrSimdValue* value, uint32_t bits, uint32_t lane, uint64_t lane_value)
{
    const uint32_t first = lane * bits;
    const uint64_t mask = bits == 64 ? UINT64_MAX : (UINT64_C(1) << bits) - 1;
    value->words[first / 64] = (value->words[first / 64] & ~(mask << (first % 64))) | ((lane_value & mask) << (first % 64));
}



typedef enum IrOptimizeFoldOp
{
    IROPT_FOLD_NONE,
    IROPT_FOLD_ADD,
    IROPT_FOLD_SUB,
    IROPT_FOLD_MUL,
    IROPT_FOLD_AND,
    IROPT_FOLD_OR,
    IROPT_FOLD_XOR,
    IROPT_FOLD_SHL,
    IROPT_FOLD_LSHR,
    IROPT_FOLD_ASHR,
    IROPT_FOLD_UDIV,
    IROPT_FOLD_UREM,
    IROPT_FOLD_SDIV,
    IROPT_FOLD_SREM,
    IROPT_FOLD_EQ,
    IROPT_FOLD_NE,
    IROPT_FOLD_ULT,
    IROPT_FOLD_ULE,
    IROPT_FOLD_SLT,
    IROPT_FOLD_SLE,
} IrOptimizeFoldOp;

typedef struct IrOptimizeFoldBatch IrOptimizeFoldBatch;
struct IrOptimizeFoldBatch
{
    uint32_t count;
    const uint32_t* operation;
    const uint32_t* width;
    const uint64_t* left;
    const uint64_t* right;
    uint64_t* result;
};

static uint64_t ir_optimize_width_mask(uint32_t width)
{
    const uint64_t result = UINT64_MAX >> (64 - width);
    return result;
}

// All operations take normalized unsigned bit patterns. Signed comparisons use the sign-bit-biased ordering;
// signed division works on magnitudes, so neither signed overflow nor implementation-defined casts enter folding.
static __attribute__((unused)) bool ir_optimize_fold_one(uint32_t operation, uint32_t width, uint64_t left, uint64_t right, uint64_t* output)
{
    bool folded = width != 0 && width <= 64;
    uint64_t result = 0;
    if (folded)
    {
        const uint64_t mask = ir_optimize_width_mask(width);
        const uint64_t sign = UINT64_C(1) << (width - 1);
        left &= mask;
        if (operation < IROPT_FOLD_SHL || operation > IROPT_FOLD_ASHR)
        {
            right &= mask;
        }
        switch (operation)
        {
            case IROPT_FOLD_ADD: result = left + right; break;
            case IROPT_FOLD_SUB: result = left - right; break;
            case IROPT_FOLD_MUL: result = left * right; break;
            case IROPT_FOLD_AND: result = left & right; break;
            case IROPT_FOLD_OR: result = left | right; break;
            case IROPT_FOLD_XOR: result = left ^ right; break;
            case IROPT_FOLD_EQ: result = left == right; break;
            case IROPT_FOLD_NE: result = left != right; break;
            case IROPT_FOLD_ULT: result = left < right; break;
            case IROPT_FOLD_ULE: result = left <= right; break;
            case IROPT_FOLD_SLT: result = (left ^ sign) < (right ^ sign); break;
            case IROPT_FOLD_SLE: result = (left ^ sign) <= (right ^ sign); break;
            case IROPT_FOLD_SHL:
            case IROPT_FOLD_LSHR:
            case IROPT_FOLD_ASHR:
            {
                folded = right < width;
                if (folded)
                {
                    if (operation == IROPT_FOLD_SHL)
                    {
                        result = left << right;
                    }
                    else
                    {
                        result = left >> right;
                        if (operation == IROPT_FOLD_ASHR && (left & sign) != 0 && right != 0)
                        {
                            result |= mask ^ (mask >> right);
                        }
                    }
                }
            } break;
            case IROPT_FOLD_UDIV:
            case IROPT_FOLD_UREM:
            {
                folded = right != 0;
                if (folded)
                {
                    result = operation == IROPT_FOLD_UDIV ? left / right : left % right;
                }
            } break;
            case IROPT_FOLD_SDIV:
            case IROPT_FOLD_SREM:
            {
                folded = right != 0 && !(left == sign && right == mask);
                if (folded)
                {
                    const bool left_negative = (left & sign) != 0;
                    const bool right_negative = (right & sign) != 0;
                    const uint64_t left_magnitude = left_negative ? (-left & mask) : left;
                    const uint64_t right_magnitude = right_negative ? (-right & mask) : right;
                    result = operation == IROPT_FOLD_SDIV ? left_magnitude / right_magnitude : left_magnitude % right_magnitude;
                    const bool negative = operation == IROPT_FOLD_SDIV ? left_negative != right_negative : left_negative;
                    if (negative)
                    {
                        result = -result;
                    }
                }
            } break;
            default: folded = false; break;
        }
        result &= mask;
    }
    if (folded)
    {
        *output = result;
    }
    return folded;
}

// A returned bit authorizes its result slot. Inactive or refused slots are left unchanged.
static __attribute__((unused)) uint16_t ir_optimize_fold_batch(IrOptimizeFoldBatch batch, uint16_t active)
{
    uint16_t folded = 0;
    if (batch.count <= BUSTER_IR_OPTIMIZE_BATCH)
    {
        for (uint32_t i = 0; i < batch.count; i += 1)
        {
            if ((active & (UINT32_C(1) << i)) != 0 && ir_optimize_fold_one(batch.operation[i], batch.width[i], batch.left[i], batch.right[i], &batch.result[i]))
            {
                folded |= UINT32_C(1) << i;
            }
        }
    }
    return folded;
}



static __m512i ir_optimize_simd_shift_bytes(uint32_t op, __m512i value, __m512i amount)
{
    const __m512i low_byte = _mm512_set1_epi16(0xff);
    const __m512i low_amount = _mm512_and_si512(amount, low_byte);
    const __m512i high_amount = _mm512_srli_epi16(amount, 8);
    __m512i low;
    __m512i high;
    // Shift each byte in a word independently. Word shifts already give zero or sign fill for every large count.
    if (op == IR_SHL)
    {
        low = _mm512_sllv_epi16(value, low_amount);
        high = _mm512_sllv_epi16(_mm512_andnot_si512(low_byte, value), high_amount);
    }
    else if (op == IR_LSHR)
    {
        low = _mm512_srlv_epi16(_mm512_and_si512(value, low_byte), low_amount);
        high = _mm512_slli_epi16(_mm512_srlv_epi16(_mm512_srli_epi16(value, 8), high_amount), 8);
    }
    else
    {
        low = _mm512_srav_epi16(_mm512_srai_epi16(_mm512_slli_epi16(value, 8), 8), low_amount);
        high = _mm512_slli_epi16(_mm512_srav_epi16(_mm512_srai_epi16(value, 8), high_amount), 8);
    }
    return _mm512_mask_blend_epi8(UINT64_C(0xaaaaaaaaaaaaaaaa), low, high);
}

static __m512i ir_optimize_simd_shift(uint32_t op, uint32_t width, __m512i value, __m512i amount)
{
    __m512i shifted;
    switch (width)
    {
        case 8: shifted = ir_optimize_simd_shift_bytes(op, value, amount); break;
        case 16:
            shifted = op == IR_SHL ? _mm512_sllv_epi16(value, amount) : op == IR_LSHR ? _mm512_srlv_epi16(value, amount) : _mm512_srav_epi16(value, amount);
            break;
        case 32:
            shifted = op == IR_SHL ? _mm512_sllv_epi32(value, amount) : op == IR_LSHR ? _mm512_srlv_epi32(value, amount) : _mm512_srav_epi32(value, amount);
            break;
        default:
            shifted = op == IR_SHL ? _mm512_sllv_epi64(value, amount) : op == IR_LSHR ? _mm512_srlv_epi64(value, amount) : _mm512_srav_epi64(value, amount);
            break;
    }
    return shifted;
}



static __attribute__((noinline)) bool prior_shift(uint32_t op, uint32_t bits, uint32_t width, const IrSimdValue operands[2], IrSimdValue* output)
{
    IrSimdValue staged = { 0 };
    static const uint32_t operations[] = { IROPT_FOLD_SHL, IROPT_FOLD_LSHR, IROPT_FOLD_ASHR };
    const uint32_t operation = operations[op];
    const bool swap = false;
    bool folded;
        folded = operation != IROPT_FOLD_NONE;
        const uint32_t lanes = bits / width;
        for (uint32_t first = 0; folded && first < lanes; first += BUSTER_IR_OPTIMIZE_BATCH)
        {
            const uint32_t count = lanes - first < BUSTER_IR_OPTIMIZE_BATCH ? lanes - first : BUSTER_IR_OPTIMIZE_BATCH;
            uint32_t operations[BUSTER_IR_OPTIMIZE_BATCH];
            uint32_t widths[BUSTER_IR_OPTIMIZE_BATCH];
            uint64_t left[BUSTER_IR_OPTIMIZE_BATCH];
            uint64_t right[BUSTER_IR_OPTIMIZE_BATCH];
            uint64_t values[BUSTER_IR_OPTIMIZE_BATCH] = { 0 };
            uint16_t active = 0;
            for (uint32_t lane = 0; lane < count; lane += 1)
            {
                operations[lane] = operation;
                widths[lane] = width;
                left[lane] = ir_simd_lane_read(operands + (swap ? 1 : 0), width, first + lane);
                right[lane] = ir_simd_lane_read(operands + (swap ? 0 : 1), width, first + lane);
                const bool shift = op == IR_SHL || op == IR_LSHR || op == IR_ASHR;
                if (shift && right[lane] >= width)
                {
                    const bool negative = (left[lane] & (UINT64_C(1) << (width - 1))) != 0;
                    values[lane] = op == IR_ASHR && negative ? UINT64_MAX >> (64 - width) : 0;
                }
                else
                {
                    active |= UINT32_C(1) << lane;
                }
            }
            const IrOptimizeFoldBatch batch = {
                .count = count,
                .operation = operations,
                .width = widths,
                .left = left,
                .right = right,
                .result = values,
            };
            const uint16_t done = ir_optimize_fold_batch(batch, active);
            folded = done == active;
            for (uint32_t lane = 0; lane < count; lane += 1)
            {
                if (op == IR_VCMP)
                {
                    staged.words[0] |= values[lane] << (first + lane);
                }
                else
                {
                    ir_simd_lane_write(&staged, width, first + lane, values[lane]);
                }
            }
        }
    *output = staged;
    return folded;
}

static __attribute__((noinline)) bool packed_shift(uint32_t op, uint32_t bits, uint32_t width, const IrSimdValue operands[2], IrSimdValue* output)
{
    IrSimdValue staged = { 0 };
        const __mmask8 words = (1u << (bits / 64)) - 1u;
        const __m512i value = _mm512_loadu_si512(operands[0].words);
        const __m512i amount = _mm512_loadu_si512(operands[1].words);
        const __m512i shifted = ir_optimize_simd_shift(op, width, value, amount);
        _mm512_storeu_si512(staged.words, _mm512_maskz_mov_epi64(words, shifted));
    *output = staged;
    return true;
}
