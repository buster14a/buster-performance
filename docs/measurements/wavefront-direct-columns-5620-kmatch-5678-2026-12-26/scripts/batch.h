// Empty emitters. Measurements exclude all folds, oracle generation and verification.
#include "key.h"
#include "mult.h"
#include "pmu.h"

enum algo { READY, OPCODE, KEY_ONLY, SCALAR, COMPRESS, HIST };
enum { FUNCTIONS = 2544, WINDOWS = 40, INPUTS = 282115, VISITS = 161434, MOPS = 213705,
       MAX_FN = 16384, MAX_VISITS = 10000, MAX_MOPS = 14000, MAX_GROUPED = 65536, RULES = 256 };
typedef struct {
    uint16_t* ord;       // destination rank among active rows, in virtual-mop order
    uint16_t* active;    // one known post-fold mask per 16 rows
} Index;
typedef struct {
    uint32_t first, end, rows, outputs;
    uint8_t count[MAX_VISITS], rule[MAX_VISITS];
    uint32_t reference[MAX_VISITS], offset[MAX_VISITS];
} Window;
static Window win[WINDOWS];
static Index slot[FUNCTIONS];
static uint8_t lookup[(1u << 17) + 3] __attribute__((aligned(64)));
static uint32_t start[RULES], capacity[RULES];
static uint32_t tags[MAX_FN + 1] __attribute__((aligned(64)));
static uint32_t entries[MAX_VISITS + 64] __attribute__((aligned(64)));
static uint32_t grouped[MAX_GROUPED] __attribute__((aligned(64)));
static uint32_t dest[MAX_VISITS], output[MAX_MOPS];
static unsigned algo;

typedef struct __attribute__((packed)) {
    uint16_t fi, i;
    uint32_t k;
    uint8_t id, n;
} Record;

static void setup(const WfOptSoAModule* m)
{
    FILE* f = fopen("bin/oracle", "rb");
    Record* trace_rows = malloc(sizeof(Record) * VISITS);
    if (!f || !trace_rows || fread(lookup, 1, sizeof(lookup), f) != sizeof(lookup) ||
        fread(trace_rows, sizeof(Record), VISITS, f) != VISITS || fgetc(f) != EOF) abort();
    fclose(f);
    if (m->func_count != FUNCTIONS) abort();
    uint32_t nrows = 0, pos = 0, mops = 0;
    for (uint32_t j = 0; j < WINDOWS; ++j) {
        Window* w = win+j;
        w->first = j*64;
        w->end = w->first+64 < FUNCTIONS ? w->first+64 : FUNCTIONS;
        uint32_t bins[RULES] = {0};
        for (uint32_t fi = w->first; fi < w->end; ++fi) {
            const WfOptSoAFunc* s = m->funcs + fi;
            if (s->inst_pad > MAX_FN) abort();
            nrows += s->inst_count;
            slot[fi].ord = calloc(s->inst_pad, sizeof(uint16_t));
            slot[fi].active = calloc(s->inst_pad / 16, sizeof(uint16_t));
            uint32_t first = pos;
            while (pos < VISITS && trace_rows[pos].fi == fi) ++pos;
            // Each function's original reverse walk prepends mops to its buffer.
            for (uint32_t p = pos; p > first; --p) {
                Record r = trace_rows[p-1];
                if (r.i >= s->inst_count || r.k != key(s,r.i) ||
                    lookup[(r.k * MULTIPLIER) >> 15] != r.id || !r.n) abort();
                uint32_t rank = w->rows++;
                if (rank >= MAX_VISITS || (slot[fi].active[r.i/16] & (1u << (r.i%16)))) abort();
                slot[fi].ord[r.i] = rank;
                slot[fi].active[r.i/16] |= 1u << (r.i%16);
                uint8_t id = algo == OPCODE ? s->op[r.i] : r.id;
                w->rule[rank] = id;
                w->reference[rank] = ((uint32_t)id << 16) | rank;
                w->count[rank] = r.n;
                w->offset[rank] = w->outputs;
                w->outputs += r.n;
                ++bins[id];
            }
        }
        if (w->outputs > MAX_MOPS) abort();
        mops += w->outputs;
        for (uint32_t b = 0; b < RULES; ++b)
            if (bins[b] > capacity[b]) capacity[b] = bins[b];
    }
    free(trace_rows);
    if (pos != VISITS || nrows != INPUTS || mops != MOPS) abort();
    uint32_t base = 0;
    for (uint32_t b = 0; b < RULES; ++b) {
        start[b] = base;
        base += capacity[b];
    }
    if (base > MAX_GROUPED) abort();
    printf("rows=%u dispatched=%u outputs=%u bins_capacity=%u\n", nrows, pos, mops, base);
}

// Derive tagged opcodes from real SoA fields, not from precomputed keys.
static inline void prepare_tags(const WfOptSoAFunc* s)
{
    for (uint32_t i = 0; i < s->inst_count; i += 16) {
        __m512i op = _mm512_cvtepu8_epi32(_mm_loadu_si128((const void*)(s->op+i)));
        __m512i ty = _mm512_cvtepu8_epi32(_mm_loadu_si128((const void*)(s->ty+i)));
        __mmask16 k = _mm512_cmpeq_epi32_mask(op, _mm512_set1_epi32(WF_IR_OP_ICONST));
        const __m512i bias = _mm512_set1_epi64(UINT64_C(0x80000000));
        const __m512i max = _mm512_set1_epi64(UINT32_MAX);
        __m512i a = _mm512_add_epi64(_mm512_load_si512(s->imm_u64+i),bias);
        __m512i b = _mm512_add_epi64(_mm512_load_si512(s->imm_u64+i+8),bias);
        uint16_t wide = _mm512_cmpgt_epu64_mask(a,max) | (_mm512_cmpgt_epu64_mask(b,max) << 8);
        op = _mm512_mask_add_epi32(op, wide & k, op, _mm512_set1_epi32(128));
        _mm512_store_si512(tags+i, _mm512_or_si512(op,_mm512_slli_epi32(ty,8)));
    }
    tags[s->inst_count] = 0;
}

static inline __m512i find_rules(const WfOptSoAFunc* s, uint32_t i)
{
    const __m512i n = _mm512_set1_epi32(s->inst_count);
    __m512i x = _mm512_min_epu32(_mm512_load_si512(s->op0+i), n);
    __m512i y = _mm512_min_epu32(_mm512_load_si512(s->op1+i), n);
    __m512i a = _mm512_i32gather_epi32(x,tags,4);
    __m512i b = _mm512_i32gather_epi32(y,tags,4);
    __m512i k = _mm512_or_si512(_mm512_load_si512(tags+i),
                      _mm512_or_si512(_mm512_slli_epi32(_mm512_and_si512(a,_mm512_set1_epi32(255)),16),
                                      _mm512_slli_epi32(b,24)));
    __m512i idx = _mm512_srli_epi32(_mm512_mullo_epi32(k,_mm512_set1_epi32((int)MULTIPLIER)),15);
    return _mm512_and_si512(_mm512_i32gather_epi32(idx,lookup,1),_mm512_set1_epi32(255));
}

static __attribute__((noinline)) uint32_t keys(const WfOptSoAModule* m, const Window* w, bool opcode)
{
    uint32_t n = 0;
    for (uint32_t fi = w->first; fi < w->end; ++fi) {
        const WfOptSoAFunc* s = m->funcs + fi;
        if (!opcode) prepare_tags(s);
        for (uint32_t i = 0; i < s->inst_count; i += 16) {
            __mmask16 mask = slot[fi].active[i/16];
            __m512i ord = _mm512_cvtepu16_epi32(_mm256_loadu_si256((const void*)(slot[fi].ord+i)));
            __m512i rule = opcode ? _mm512_cvtepu8_epi32(_mm_loadu_si128((const void*)(s->op+i)))
                                  : find_rules(s,i);
            __m512i rec = _mm512_or_si512(_mm512_slli_epi32(rule,16),ord);
            _mm512_mask_compressstoreu_epi32(entries+n,mask,rec);
            n += __builtin_popcount(mask);
        }
    }
    return n;
}

// Compare a cheap indexed scatter, per-mask vpcompressd and two-pass counting.
// None of the three receives per-window offsets or the number of occupied bins.
static __attribute__((noinline)) void group_rows(const uint32_t* in, uint32_t n,
                                                 uint32_t* begin, uint32_t* next)
{
    if (algo == HIST) {
        uint32_t count[RULES] = {0};
        for (uint32_t i = 0; i < n; ++i) ++count[in[i] >> 16];
        uint32_t off = 0;
        for (unsigned r = 0; r < RULES; ++r) {
            begin[r] = next[r] = off;
            off += count[r];
        }
    } else {
        memcpy(next, start, sizeof(start));
    }
    if (algo == COMPRESS) {
        for (uint32_t i = 0; i < n; i += 16) {
            __mmask16 left = n-i >= 16 ? 0xffffu : (1u << (n-i)) - 1;
            __m512i v = _mm512_load_si512(in+i);
            __m512i id = _mm512_srli_epi32(v,16);
            while (left) {
                uint32_t r = in[i+__builtin_ctz(left)] >> 16;
                __mmask16 k = _mm512_mask_cmpeq_epi32_mask(left,id,_mm512_set1_epi32(r));
                _mm512_mask_compressstoreu_epi32(grouped+next[r],k,v);
                next[r] += __builtin_popcount(k);
                left ^= k;
            }
        }
    } else {
        for (uint32_t i = 0; i < n; ++i) {
            uint32_t pair = in[i];
            grouped[next[pair >> 16]++] = pair;
        }
    }
}

// One marker at the beginning of each variable-length result. Real emitters
// would write all 32-byte mops. The trace has no zero-length results.
static __attribute__((noinline)) void dispatch(const Window* w, const uint32_t* begin, const uint32_t* next)
{
    uint32_t sum = 0;
    for (uint32_t i = 0; i < w->rows; ++i) {
        dest[i] = sum;
        sum += w->count[i];
    }
    for (uint32_t r = 0; r < RULES; ++r)
        for (uint32_t j = begin[r]; j < next[r]; ++j) {
            uint32_t pair = grouped[j];
            output[dest[(uint16_t)pair]] = pair;
        }
}

static void check(const Window* w, const uint32_t* in, const uint32_t* begin, const uint32_t* next)
{
    bool seen[MAX_VISITS] = {false};
    for (uint32_t i = 0; i < w->rows; ++i) {
        uint32_t rank = (uint16_t)in[i];
        if (rank >= w->rows || seen[rank] || in[i] != w->reference[rank]) abort();
        seen[rank] = true;
    }
    if (algo == KEY_ONLY) return;
    uint32_t n = 0;
    for (uint32_t r = 0; r < RULES; ++r) {
        if (next[r] < begin[r] || next[r]-begin[r] > capacity[r]) abort();
        for (uint32_t j = begin[r]; j < next[r]; ++j) {
            uint32_t rank = (uint16_t)grouped[j];
            if (rank >= w->rows || w->rule[rank] != r || !seen[rank] ||
                dest[rank] != w->offset[rank] || output[w->offset[rank]] != w->reference[rank]) abort();
            seen[rank] = false;
            ++n;
        }
    }
    if (n != w->rows) abort();
}

static __attribute__((noinline)) void batch(const WfOptSoAModule* m, bool verify)
{
    for (unsigned j = 0; j < WINDOWS; ++j) {
        const Window* w = win+j;
        const uint32_t* in = algo == READY ? w->reference : entries;
        if (algo != READY && keys(m, w, algo == OPCODE) != w->rows) abort();
        uint32_t offsets[RULES], next[RULES];
        uint32_t* begin = algo == HIST ? offsets : start;
        if (algo != KEY_ONLY) {
            if (verify) memset(output, 255, sizeof(output));
            group_rows(in,w->rows,begin,next);
            dispatch(w,begin,next);
        }
        __asm__ volatile("" : : "r"(in), "r"(output) : "memory");
        if (verify) check(w,in,begin,next);
    }
}

static void run_batches(const WfOptSoAModule* mod)
{
    algo = atoi(getenv("ARM"));
    setup(mod);
    pmu_start();
    batch(mod,false);
    pmu_print("first",pmu_read(true));
    pmu_start();
    for (unsigned i = 0; i < 32; ++i) batch(mod,false);
    pmu_print("repeat32",pmu_read(true));
    batch(mod,true);
    printf("order ok arm=%u\n",algo);
}
