// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. Derived from Buster IR optimizer sources.
#define _GNU_SOURCE
#include <x86intrin.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#define BUSTER_IR_OP_TABLE 128

typedef enum IrOp
{
    IR_INVALID,
    IR_CONST,
    IR_UNDEF,
    IR_PARAM,
    IR_COPY,
    IR_ADD,
    IR_SUB,
    IR_MUL,
    IR_SDIV,
    IR_UDIV,
    IR_SREM,
    IR_UREM,
    IR_AND,
    IR_OR,
    IR_XOR,
    IR_SHL,
    IR_LSHR,
    IR_ASHR,
    IR_NEG,
    IR_NOT,
    IR_FADD,
    IR_FSUB,
    IR_FMUL,
    IR_FDIV,
    IR_FNEG,
    IR_ICMP,
    IR_FCMP,
    IR_SELECT,
    IR_TRUNC,
    IR_ZEXT,
    IR_SEXT,
    IR_FTRUNC,
    IR_FEXT,
    IR_SITOFP,
    IR_UITOFP,
    IR_FPTOSI,
    IR_FPTOUI,
    IR_INTTOPTR,
    IR_PTRTOINT,
    IR_BITCAST,
    IR_STACK_ADDR,
    IR_SYMBOL_ADDR,
    IR_ADDRESS,
    IR_LOAD,
    IR_STORE,
    IR_CALL,
    IR_CALL_INDIRECT,
    IR_PHI,
    IR_BR,
    IR_CBR,
    IR_SWITCH,
    IR_RET,
    IR_UNREACHABLE,
    IR_ALLOCA,
    IR_STACK_SAVE,
    IR_STACK_RESTORE,
    IR_BR_INDIRECT,
    IR_VCONST,
    IR_VCMP,
    IR_VSELECT,
    // A frame slot's lifetime (#177): `a` the slot, `b` 0 where its object's lifetime starts and 1 where it ends. It
    // reads and writes nothing: the slot's bytes are indeterminate after a start, and no access may come after an end
    // until the next start. A slot with no marker lives throughout its function; one with markers is live where some
    // path from a start reaches without an end, which Tier 1's frame planner colors (tier1_emit_cfg_lifetimes).
    IR_LIFETIME,
    // A memory fence (#1059): `a` its order, C's memory_order (BUSTER_IR_FENCE_ORDER: relaxed to seq_cst), and its scope
    // (BUSTER_IR_FENCE_SIGNAL: a signal fence, against a signal handler on the same thread alone; without it, a thread
    // fence). It reads and writes no value, but no pass moves a load, a store or a call across it, eliminates one past it
    // or drops it: an effect as an unknown call's on memory, without a call's registers. The typed stream's FENCE.
    IR_FENCE,
    // A pure operation of two integers of its type that C has no operator for (#141), `c` which one
    // (BUSTER_IR_INTRINSIC_*): the high 64 bits of an I64's unsigned product, a times b as 128 bits (mulhu: the high half
    // of a 128-bit integer's product, which Tier 1's split of the 128-bit integers into halves makes, ir_wide.c, and
    // x86's mul gives in rdx), and the x86 builtins' scalar bit manipulations of an I32 or an I64, BMI2's pdep and pext
    // (a's bits deposited at, or extracted from, mask b's set bits) and bzhi (a with its bits from b's low byte up
    // cleared), and BMI1's bextr (a's bits from b's low byte up, as many as its second byte says), whose x86 rows the
    // typed stream's lowering admits (ir_simd_typed.c). The unary splat (#1450) repeats scalar a's raw bits throughout
    // a vector result; its scalar type gives the lane width, b is absent and flags are zero. It does no arithmetic,
    // including on floating operands, so signed zeros and NaN payloads are unchanged. The vector width changes (#1840:
    // extract, widen and insert) move a vector's bits whole between widths, their part in flags, and the permutes (#1840:
    // permute, shuffle, align and shuffle_lanes) move lanes of two vectors, their immediate in flags; the conversions
    // (#1840: extend and truncate) widen or narrow integer lanes, their lanes and mode in flags.
    IR_INTRINSIC,
    // An atomic read/modify/write (#1059): `a` the object's address, `b` the operand, of the result's type (an integer of
    // 1, 2, 4 or 8 bytes), and its flags BUSTER_IR_ATOMIC with its C memory order and its operation
    // (BUSTER_IR_RMW_OPERATION: an exchange, an addition or a compare-exchange, whose desired value, of the result's type,
    // is its `c`, which the others haven't). It returns the object's old value and leaves the operand (an exchange), the
    // sum (an addition) or, where the old value is the operand, the desired value (a compare-exchange) in it, as one
    // locked access; no pass moves an access across it or eliminates it, as an atomic store's and load's. The typed
    // stream's ATOMIC_RMW and ATOMIC_CAS.
    IR_ATOMIC_RMW,
    // A masked vector load (#1840): `a` the address, `b` the mask and `c` the passthrough, a vector of the result's type;
    // its flags the lanes (an IrSimdLane of integers, as a vselect's), whose mask `b` is (ir_lane_mask), and its
    // alignment_log2 a load's. Its lane i is the lane at the address's lane i where b's bit i is set, and the
    // passthrough's lane i where it isn't. A lane whose bit is clear is never read, so it can't fault: the masked
    // builtins' tail reads past an array's end are defined (vmovdqu8 to vmovdqu64 zmm{k}, [p]). A load's effect on
    // memory, of the set lanes' bytes alone: no pass moves it across a store or eliminates it but as an unused load.
    IR_MASKED_LOAD,
    // A masked vector store (#1840): `a` the address, `b` the stored vector and `c` the mask, its flags the lanes as a
    // masked load's and its alignment_log2 a store's. It writes the vector's lane i at the address's lane i where c's bit
    // i is set, and no byte of a lane whose bit is clear (vmovdqu8 to vmovdqu64 [p]{k}, zmm). A store's effect.
    IR_MASKED_STORE,
    // A compressing store (#1840): `a` the address, `b` the stored vector and `c` the mask, its flags the lanes and its
    // alignment_log2 a store's, as a masked store's. It writes the lanes whose bits are set one after another from the
    // address, in the lanes' order, and no other byte (vpcompressb to vpcompressq [p]{k}, zmm): the mask's population
    // count of lanes. A store's effect, of the vector's bytes at the address at most.
    IR_COMPRESS_STORE,
    // A gather (#1840): `a` the base address, `b` the index vector and `c` the mask of the result's lanes, its flags the
    // lanes (an IrSimdLane of integers, as a masked load's) and its alignment_log2 the scale's log2 (0 to 3). Its lane i is
    // the lane's bytes at a + sext(b's element i) * scale where c's bit i is set, and 0 where it isn't; the index's
    // elements are its bits over the result's lanes, dwords or qwords. A lane whose bit is clear is never read, so it
    // can't fault, as a masked load's (vpgatherdd to vpgatherqq zmm{k}, [a + zmm * scale], into a zeroed register). A
    // load's effect, of any memory.
    IR_GATHER,
    // A fused multiply-add (#1840) of floats or doubles: a * b + c, rounded once at the current rounding. Where a, b or c
    // is a NaN, the first of them in that order, quieted; where the product or the sum is invalid (an infinity times zero,
    // or infinities of opposite signs) of no NaN, the default NaN, a negative quiet NaN of no payload. x86's FMA3 forms
    // compute this in each of their orders, 132, 213 and 231 (vfmadd213sd b, a, c's a * b + c), on Intel's and AMD's
    // (#1840's check over 3,375 operand triples): the product's operands in the formula's order, then the addend's.
    IR_FMA,
    // A scatter (#1840): `a` the base address and `b` the index vector, as a gather's, and in the extra array at `c`
    // (ir_extra_value) the stored vector, then the mask of its lanes; its flags the lanes (i32 or i64) and its
    // alignment_log2 the scale's log2 (0 to 3). Lane i, where the mask's bit i is set, is written at a + sext(b's element
    // i) * scale, the lanes in order from lane 0, so that of two set lanes at one address the higher lane's bytes stay; a
    // clear lane writes nothing (vpscatterdd to vpscatterqq [a + zmm * scale]{k}, zmm). A store's effect, of any memory.
    IR_SCATTER,
    // A secondary result of an asm body (#2144): a is the body's IR_CALL, and b its register code (GPR 0..15,
    // XMM 16..31). The value is captured when the body finishes, together with the call's primary result, not when
    // this projection is visited. It stays after that call in the same block; each secondary register has at most
    // one projection. Ordinary value uses may read it in any block dominated by that definition.
    IR_ASM_RESULT,
    IR_OP_COUNT,
} IrOp;

#define BUSTER_IR_OPTIMIZE_RIGHT_ZERO 1u
#define BUSTER_IR_OPTIMIZE_LEFT_ZERO 2u
#define BUSTER_IR_OPTIMIZE_RIGHT_ONE 4u
#define BUSTER_IR_OPTIMIZE_LEFT_ONE 8u
#define BUSTER_IR_OPTIMIZE_RIGHT_ONES 16u
#define BUSTER_IR_OPTIMIZE_LEFT_ONES 32u
// A conversion back to its operand's operand's type (#3311): a bitcast of a bitcast, and a truncation of an extension.
// SROA's eightbytes (ir_sroa_widen) carry a double's bits as an i64 and a narrow field's as its extension. An `and` of
// an undef is no identity: SCCP folds it to zero (ir_optimize_transfer, #3424).
#define BUSTER_IR_OPTIMIZE_ROUND_TRIP 64u
static const uint8_t base_kinds[BUSTER_IR_OP_TABLE] = {
    [IR_BITCAST] = BUSTER_IR_OPTIMIZE_ROUND_TRIP,
    [IR_TRUNC] = BUSTER_IR_OPTIMIZE_ROUND_TRIP,
    [IR_ADD] = BUSTER_IR_OPTIMIZE_RIGHT_ZERO | BUSTER_IR_OPTIMIZE_LEFT_ZERO,
    [IR_SUB] = BUSTER_IR_OPTIMIZE_RIGHT_ZERO,
    [IR_OR] = BUSTER_IR_OPTIMIZE_RIGHT_ZERO | BUSTER_IR_OPTIMIZE_LEFT_ZERO,
    [IR_XOR] = BUSTER_IR_OPTIMIZE_RIGHT_ZERO | BUSTER_IR_OPTIMIZE_LEFT_ZERO,
    [IR_SHL] = BUSTER_IR_OPTIMIZE_RIGHT_ZERO,
    [IR_LSHR] = BUSTER_IR_OPTIMIZE_RIGHT_ZERO,
    [IR_ASHR] = BUSTER_IR_OPTIMIZE_RIGHT_ZERO,
    [IR_MUL] = BUSTER_IR_OPTIMIZE_RIGHT_ONE | BUSTER_IR_OPTIMIZE_LEFT_ONE,
    [IR_UDIV] = BUSTER_IR_OPTIMIZE_RIGHT_ONE,
    [IR_SDIV] = BUSTER_IR_OPTIMIZE_RIGHT_ONE,
    [IR_AND] = BUSTER_IR_OPTIMIZE_RIGHT_ONES | BUSTER_IR_OPTIMIZE_LEFT_ONES,
};

// The identities' candidates among `count` (at most 64) operations, a bit each, by their opcodes' kinds. Only these few
// read their operands' lattice states.
static uint64_t base_scan(const uint8_t* operations, uint32_t count)
{
    uint64_t candidates = 0;
    for (uint32_t lane = 0; lane < count; lane += 1)
    {
        candidates |= (uint64_t)(base_kinds[operations[lane]] != 0) << lane;
    }
    return candidates;
}

#define BUSTER_INLINE static inline __attribute__((always_inline))
#define BUSTER_IR_OPTIMIZE_RIGHT_ZERO 1u
#define BUSTER_IR_OPTIMIZE_LEFT_ZERO 2u
#define BUSTER_IR_OPTIMIZE_RIGHT_ONE 4u
#define BUSTER_IR_OPTIMIZE_LEFT_ONE 8u
#define BUSTER_IR_OPTIMIZE_RIGHT_ONES 16u
#define BUSTER_IR_OPTIMIZE_LEFT_ONES 32u
// A conversion back to its operand's operand's type (#3311): a bitcast of a bitcast, and a truncation of an extension.
// SROA's eightbytes (ir_sroa_widen) carry a double's bits as an i64 and a narrow field's as its extension. An `and` of
// an undef is no identity: SCCP folds it to zero (ir_optimize_transfer, #3424).
#define BUSTER_IR_OPTIMIZE_ROUND_TRIP 64u
#define BUSTER_IR_OPTIMIZE_IDENTITIES(ROW) \
    ROW(IR_BITCAST, BUSTER_IR_OPTIMIZE_ROUND_TRIP) \
    ROW(IR_TRUNC, BUSTER_IR_OPTIMIZE_ROUND_TRIP) \
    ROW(IR_ADD, BUSTER_IR_OPTIMIZE_RIGHT_ZERO | BUSTER_IR_OPTIMIZE_LEFT_ZERO) \
    ROW(IR_SUB, BUSTER_IR_OPTIMIZE_RIGHT_ZERO) \
    ROW(IR_OR, BUSTER_IR_OPTIMIZE_RIGHT_ZERO | BUSTER_IR_OPTIMIZE_LEFT_ZERO) \
    ROW(IR_XOR, BUSTER_IR_OPTIMIZE_RIGHT_ZERO | BUSTER_IR_OPTIMIZE_LEFT_ZERO) \
    ROW(IR_SHL, BUSTER_IR_OPTIMIZE_RIGHT_ZERO) \
    ROW(IR_LSHR, BUSTER_IR_OPTIMIZE_RIGHT_ZERO) \
    ROW(IR_ASHR, BUSTER_IR_OPTIMIZE_RIGHT_ZERO) \
    ROW(IR_MUL, BUSTER_IR_OPTIMIZE_RIGHT_ONE | BUSTER_IR_OPTIMIZE_LEFT_ONE) \
    ROW(IR_UDIV, BUSTER_IR_OPTIMIZE_RIGHT_ONE) \
    ROW(IR_SDIV, BUSTER_IR_OPTIMIZE_RIGHT_ONE) \
    ROW(IR_AND, BUSTER_IR_OPTIMIZE_RIGHT_ONES | BUSTER_IR_OPTIMIZE_LEFT_ONES)

#define BUSTER_IR_OPTIMIZE_IDENTITY_ENTRY(op, kind) [op] = kind,
static const uint8_t ir_optimize_identity_kinds[BUSTER_IR_OP_TABLE] = {
    BUSTER_IR_OPTIMIZE_IDENTITIES(BUSTER_IR_OPTIMIZE_IDENTITY_ENTRY)
};
#undef BUSTER_IR_OPTIMIZE_IDENTITY_ENTRY

#define BUSTER_IR_OPTIMIZE_IDENTITY_BIT(op, kind) | (UINT64_C(1) << (op))
static const uint64_t ir_optimize_identity_bits = 0 BUSTER_IR_OPTIMIZE_IDENTITIES(BUSTER_IR_OPTIMIZE_IDENTITY_BIT);
#undef BUSTER_IR_OPTIMIZE_IDENTITY_BIT
#undef BUSTER_IR_OPTIMIZE_IDENTITIES

// Inactive bytes load as zero, the invalid opcode with no identity bit. The shuffle uses the low six bits of each
// opcode, so exclude higher opcodes before looking them up.
BUSTER_INLINE uint64_t ir_optimize_identity_mask(const void* operations, __mmask64 active)
{
    _Static_assert(IR_INVALID == 0, "zeroed lanes must contain the invalid opcode");
    const __m512i codes = _mm512_maskz_loadu_epi8(active, operations);
    const __mmask64 indexed = _mm512_cmplt_epu8_mask(codes, _mm512_set1_epi8(64));
    return _mm512_mask_bitshuffle_epi64_mask(indexed, _mm512_set1_epi64((int64_t)ir_optimize_identity_bits), codes);
}

// Only selected operations need their operands' lattice states. A masked-off suffix across a page boundary is slow
// on Zen 5. Move that load back to end at the last active byte, and renumber the mask back to the input's lanes.
static uint64_t head_scan(const uint8_t* operations, uint32_t count)
{
    const uintptr_t address = (uintptr_t)operations;
    uint64_t candidates;
    if (__builtin_expect((address & 4095u) > 4096u - 64u, 0))
    {
        const uint32_t shift = (64u - count) & 63u;
        const __mmask64 active = count != 0 ? UINT64_MAX << shift : 0;
        candidates = ir_optimize_identity_mask((const void*)(address - shift), active) >> shift;
    }
    else
    {
        candidates = ir_optimize_identity_mask(operations, _bzhi_u64(UINT64_MAX, count));
    }
    return candidates;
}


static uint64_t start_cycles(void)
{
    _mm_lfence();
    return __rdtsc();
}

static uint64_t finish_cycles(void)
{
    unsigned int auxiliary;
    const uint64_t cycles = __rdtscp(&auxiliary);
    _mm_lfence();
    return cycles;
}

static volatile uint64_t result_sink;

#define TIME_SCAN(name, scan) \
    static __attribute__((noinline)) uint64_t name(const uint8_t* operations, uint32_t width, uint32_t step) \
    { \
        const uint64_t begin = start_cycles(); \
        uint64_t result = 0; \
        for (uint32_t i = 0; i < 200000; i += 1) \
        { \
            const uint8_t* packet = operations + (i & 63u) * step; \
            __asm__ volatile("" : : "r"(packet) : "memory"); \
            result += scan(packet, width); \
        } \
        const uint64_t duration = finish_cycles() - begin; \
        result_sink = result; \
        return duration; \
    }
TIME_SCAN(time_base, base_scan)
TIME_SCAN(time_head, head_scan)
#undef TIME_SCAN

int main(void)
{
    if (memcmp(base_kinds, ir_optimize_identity_kinds, sizeof(base_kinds)) != 0)
    {
        return 1;
    }
    _Alignas(64) uint8_t operations[64 * 64 + 4];
    uint32_t seed = 163u;
    for (uint32_t i = 0; i < sizeof(operations); i += 1)
    {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        operations[i] = (uint8_t)(seed % BUSTER_IR_OP_TABLE);
    }
    const size_t page = (size_t)sysconf(_SC_PAGESIZE);
    uint8_t* guarded = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (guarded == MAP_FAILED || mprotect(guarded + page, page, PROT_NONE) != 0)
    {
        return 1;
    }
    puts("round,placement,width,base_ticks,head_ticks");
    for (uint32_t placement = 0; placement < 3; placement += 1)
    {
        for (uint32_t width = 0; width <= 64; width += 1)
        {
            const uint32_t step = placement == 2 ? 0 : 64;
            uint8_t* input = placement == 2 ? guarded + page - width : operations + placement * 3;
            if (placement == 2)
            {
                memcpy(input, operations, width);
            }
            for (uint32_t i = 0; i < 64; i += 1)
            {
                if (head_scan(input + i * step, width) != base_scan(input + i * step, width))
                {
                    return 1;
                }
            }
            time_base(input, width, step);
            time_head(input, width, step);
            for (uint32_t round = 0; round < 9; round += 1)
            {
                uint64_t baseline;
                uint64_t candidate;
                if (round % 2 == 0)
                {
                    baseline = time_base(input, width, step);
                    candidate = time_head(input, width, step);
                }
                else
                {
                    candidate = time_head(input, width, step);
                    baseline = time_base(input, width, step);
                }
                printf("%u,%u,%u,%" PRIu64 ",%" PRIu64 "\n", round, placement, width, baseline, candidate);
            }
        }
    }
    return munmap(guarded, 2 * page) != 0;
}
