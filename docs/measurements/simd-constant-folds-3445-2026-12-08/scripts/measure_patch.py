#!/usr/bin/env python3
# Not for merge (#3445): `test-ir-optimize --measure-folds` times ir_optimize_simd_fold a cell at a time and prints
# `cell ticks-per-fold folded`: the lowest of 9 rounds of 16,384 folds over 32 operand sets, by rdtsc. A cell is an
# operation, a lane kind, a vector size and a shape of operands (exact: every lane folds; first, last: one lane that
# cannot fold, at the vector's first or last lane; integer cells have the one shape). The scalar-* cells time the scalar
# floating fold (ir_optimize_float_binary, #2720), which takes the same function as a vector of one lane: exact
# operands, and inexact ones.
# Usage: measure_patch.py TREE (main's tree or the change's: the same text applies to both)
import sys
p = sys.argv[1] + '/src/buster/compiler/ir_optimize_test.c'
s = open(p).read()
helper = r'''
// MEASURE (#3445, not for merge).
static volatile uint64_t ir_optimize_measure_sink;
static void ir_optimize_measure_cell(const char* name, uint32_t type, uint32_t lane, uint32_t op, uint32_t predicate, const IrSimdValue sets[32][3])
{
    __typeof__(*((IrFunction*)0)->op) ops[4] = { IR_VCONST, IR_VCONST, IR_VCONST, 0 };
    __typeof__(*((IrFunction*)0)->type) types[4] = { 0 };
    __typeof__(*((IrFunction*)0)->flags) flags[4] = { 0 };
    __typeof__(*((IrFunction*)0)->a) as[4] = { 0, 1, 2, 0 };
    __typeof__(*((IrFunction*)0)->b) bs[4] = { 0, 0, 0, 1 };
    __typeof__(*((IrFunction*)0)->c) cs[4] = { 0, 0, 0, 0 };
    ops[3] = (__typeof__(ops[0]))op;
    types[0] = types[1] = types[2] = (__typeof__(types[0]))type;
    types[3] = (__typeof__(types[0]))(op == IR_VCMP ? ir_lane_mask(type, lane) : type);
    flags[3] = (__typeof__(flags[0]))lane;
    cs[3] = (__typeof__(cs[0]))(op == IR_VCMP ? predicate : op == IR_FMA ? 2 : 0);
    IrFunction f = { 0 };
    f.op = ops;
    f.type = types;
    f.flags = flags;
    f.a = as;
    f.b = bs;
    f.c = cs;
    uint64_t best = UINT64_MAX;
    uint32_t folded = 0;
    for (uint32_t round = 0; round < 9; round += 1)
    {
        IrSimdValue value = { 0 };
        uint64_t sum = 0;
        uint32_t count = 0;
        unsigned int aux;
        _mm_lfence();
        const uint64_t begin = __rdtsc();
        for (uint32_t i = 0; i < 16384; i += 1)
        {
            const bool ok = ir_optimize_simd_fold(&f, 3, sets[i & 31], &value);
            sum += value.words[i & 7] + ok;
            count += ok;
        }
        const uint64_t end = __rdtscp(&aux);
        _mm_lfence();
        ir_optimize_measure_sink = sum;
        best = end - begin < best ? end - begin : best;
        folded = count;
    }
    printf("%s-%u %.2f %u\n", name, ir_type_bits[type], (double)best / 16384.0, folded);
}

static void ir_optimize_measure_scalar(const char* name, uint32_t width, uint32_t op, uint32_t predicate, const uint64_t pairs[32][2])
{
    uint64_t best = UINT64_MAX;
    uint32_t folded = 0;
    for (uint32_t round = 0; round < 9; round += 1)
    {
        uint64_t value = 0;
        uint64_t sum = 0;
        uint32_t count = 0;
        unsigned int aux;
        _mm_lfence();
        const uint64_t begin = __rdtsc();
        for (uint32_t i = 0; i < 16384; i += 1)
        {
            const bool ok = ir_optimize_float_binary(op, width, predicate, pairs[i & 31][0], pairs[i & 31][1], &value);
            sum += value + ok;
            count += ok;
        }
        const uint64_t end = __rdtscp(&aux);
        _mm_lfence();
        ir_optimize_measure_sink = sum;
        best = end - begin < best ? end - begin : best;
        folded = count;
    }
    printf("%s-%u %.2f %u\n", name, width, (double)best / 16384.0, folded);
}

static uint64_t ir_optimize_measure_float(uint32_t width, double value)
{
    uint64_t bits = 0;
    if (width == 32)
    {
        const float narrow = (float)value;
        uint32_t b;
        memcpy(&b, &narrow, sizeof(b));
        bits = b;
    }
    else
    {
        memcpy(&bits, &value, sizeof(bits));
    }
    return bits;
}

static int ir_optimize_measure_folds(void)
{
    static const char* const shapes[3] = { "exact", "first", "last" };
    static const char* const predicates[IR_PREDICATE_COUNT] = { "eq", "ne", "lt", "le", "gt", "ge", "ult", "ule", "ugt", "uge" };
    static IrSimdValue sets[32][3];
    char name[96];
    uint64_t random = UINT64_C(0x9e3779b97f4a7c15);
    for (uint32_t type = IR_V4I32; type <= IR_V16I32; type += 1)
    {
        const uint32_t bits = ir_type_bits[type];
        // Floating lanes: sums, differences, products and quotients of a small number and a power of two are exact;
        // those of 1/3's nearest value, and a quotient by 11, are not.
        for (uint32_t lane = IR_SIMD_LANE_F32; lane <= IR_SIMD_LANE_F64; lane += 1)
        {
            const uint32_t width = ir_simd_lane_bits((IrSimdLane)lane);
            static const uint8_t operations[] = { IR_FADD, IR_FSUB, IR_FMUL, IR_FDIV, IR_FMA, IR_SITOFP, IR_UITOFP, IR_FPTOSI, IR_FPTOUI };
            static const char* const names[] = { "fadd", "fsub", "fmul", "fdiv", "fma", "sitofp", "uitofp", "fptosi", "fptoui" };
            for (uint32_t o = 0; o < sizeof(operations); o += 1)
            {
                const uint32_t op = operations[o];
                for (uint32_t shape = 0; shape < 3; shape += 1)
                {
                    memset(sets, 0, sizeof(sets));
                    for (uint32_t set = 0; set < 32; set += 1)
                    {
                        for (uint32_t element = 0; element < bits / width; element += 1)
                        {
                            random = random * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
                            const double a = (double)(1 + ((random >> 33) & 7)) * (double)(1 << ((random >> 40) & 3));
                            // Greater than any a, so that no difference cancels (a zero difference's sign is the rounding's).
                            const double b = (double)(1024 << ((random >> 44) & 3));
                            const double c = (double)(1 + ((random >> 48) & 7));
                            const bool odd = shape != 0 && element == (shape == 1 ? 0 : bits / width - 1);
                            uint64_t x = ir_optimize_measure_float(width, a);
                            // No a is a multiple of 11, so a quotient by it is not exact.
                            uint64_t y = ir_optimize_measure_float(width, odd ? 11.0 : b);
                            uint64_t z = ir_optimize_measure_float(width, c);
                            if (op == IR_FADD || op == IR_FSUB || op == IR_FMUL || op == IR_FMA)
                            {
                                // An inexact sum or product: a value with every significand bit set.
                                y = odd ? ir_optimize_measure_float(width, 1.0 / 3.0) : y;
                                x = odd ? ir_optimize_measure_float(width, 1.0 / 3.0) + 1 : x;
                            }
                            else if (op == IR_SITOFP || op == IR_UITOFP)
                            {
                                // An integer of more significant bits than the format holds.
                                x = odd ? (width == 32 ? UINT64_C(0x01000001) : UINT64_C(0x0020000000000001)) : (uint64_t)a;
                            }
                            else if (op == IR_FPTOSI || op == IR_FPTOUI)
                            {
                                x = ir_optimize_measure_float(width, odd ? 2.5 : a);
                            }
                            ir_simd_lane_write(&sets[set][0], width, element, x);
                            ir_simd_lane_write(&sets[set][1], width, element, y);
                            ir_simd_lane_write(&sets[set][2], width, element, z);
                        }
                    }
                    snprintf(name, sizeof(name), "%s-f%u-%s", names[o], width, shapes[shape]);
                    ir_optimize_measure_cell(name, type, lane, op, IR_EQ, sets);
                }
            }
            for (uint32_t predicate = IR_EQ; predicate <= IR_GE; predicate += 1)
            {
                memset(sets, 0, sizeof(sets));
                for (uint32_t set = 0; set < 32; set += 1)
                {
                    for (uint32_t element = 0; element < bits / width; element += 1)
                    {
                        random = random * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
                        ir_simd_lane_write(&sets[set][0], width, element, ir_optimize_measure_float(width, (double)((random >> 33) & 7)));
                        ir_simd_lane_write(&sets[set][1], width, element, ir_optimize_measure_float(width, (double)((random >> 40) & 7)));
                    }
                }
                snprintf(name, sizeof(name), "fcmp-%s-f%u-exact", predicates[predicate], width);
                ir_optimize_measure_cell(name, type, lane, IR_VCMP, predicate, sets);
            }
        }
        static const uint8_t integer_lanes[] = { IR_SIMD_LANE_I8, IR_SIMD_LANE_I16, IR_SIMD_LANE_I32, IR_SIMD_LANE_I64 };
        for (uint32_t l = 0; l < sizeof(integer_lanes); l += 1)
        {
            const uint32_t lane = integer_lanes[l];
            const uint32_t width = ir_simd_lane_bits((IrSimdLane)lane);
            memset(sets, 0, sizeof(sets));
            for (uint32_t set = 0; set < 32; set += 1)
            {
                for (uint32_t element = 0; element < bits / width; element += 1)
                {
                    random = random * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
                    const uint64_t a = random >> 11;
                    random = random * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
                    const uint64_t b = (random >> 60) == 0 ? a : random >> 11;
                    ir_simd_lane_write(&sets[set][0], width, element, a);
                    ir_simd_lane_write(&sets[set][1], width, element, b);
                }
            }
            static const uint8_t operations[] = { IR_ADD, IR_SUB, IR_MUL, IR_AND, IR_OR, IR_XOR, IR_NOT };
            static const char* const names[] = { "add", "sub", "mul", "and", "or", "xor", "not" };
            for (uint32_t o = 0; o < sizeof(operations); o += 1)
            {
                snprintf(name, sizeof(name), "%s-i%u", names[o], width);
                ir_optimize_measure_cell(name, type, lane, operations[o], IR_EQ, sets);
            }
            for (uint32_t predicate = 0; predicate < IR_PREDICATE_COUNT; predicate += 1)
            {
                snprintf(name, sizeof(name), "icmp-%s-i%u", predicates[predicate], width);
                ir_optimize_measure_cell(name, type, lane, IR_VCMP, predicate, sets);
            }
        }
    }
    for (uint32_t width = 32; width <= 64; width += 32)
    {
        static const uint8_t operations[] = { IR_FADD, IR_FSUB, IR_FMUL, IR_FDIV };
        static const char* const names[] = { "fadd", "fsub", "fmul", "fdiv" };
        static const char* const scalar_shapes[2] = { "exact", "inexact" };
        static uint64_t pairs[32][2];
        for (uint32_t o = 0; o < sizeof(operations); o += 1)
        {
            for (uint32_t shape = 0; shape < 2; shape += 1)
            {
                for (uint32_t set = 0; set < 32; set += 1)
                {
                    random = random * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
                    const double a = (double)(1 + ((random >> 33) & 7)) * (double)(1 << ((random >> 40) & 3));
                    const double b = (double)(1024 << ((random >> 44) & 3));
                    const bool division = operations[o] == IR_FDIV;
                    pairs[set][0] = shape != 0 && !division ? ir_optimize_measure_float(width, 1.0 / 3.0) + 1 : ir_optimize_measure_float(width, a);
                    pairs[set][1] = ir_optimize_measure_float(width, shape == 0 ? b : division ? 11.0 : 1.0 / 3.0);
                }
                snprintf(name, sizeof(name), "scalar-%s-f%u-%s", names[o], width, scalar_shapes[shape]);
                ir_optimize_measure_scalar(name, width, operations[o], IR_EQ, pairs);
            }
        }
        for (uint32_t predicate = IR_EQ; predicate <= IR_GE; predicate += 1)
        {
            for (uint32_t set = 0; set < 32; set += 1)
            {
                random = random * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
                pairs[set][0] = ir_optimize_measure_float(width, (double)((random >> 33) & 7));
                pairs[set][1] = ir_optimize_measure_float(width, (double)((random >> 40) & 7));
            }
            snprintf(name, sizeof(name), "scalar-fcmp-%s-f%u-exact", predicates[predicate], width);
            ir_optimize_measure_scalar(name, width, IR_FCMP, predicate, pairs);
        }
    }
    return 0;
}
'''
def rep(old, new):
    global s
    assert s.count(old) == 1, (s.count(old), old)
    s = s.replace(old, new)
anchor = "static __attribute__((unused)) int run_ir_optimize_tests(int argc, char** argv)\n{"
rep(anchor, helper + '\n' + anchor)
rep('''    bool arguments_valid = true;
    bool print_text = false;
''', '''    bool arguments_valid = true;
    bool print_text = false;
    if (argc == 2 && strcmp(argv[1], "--measure-folds") == 0)
    {
        return ir_optimize_measure_folds();
    }
''')
open(p, 'w').write(s)
