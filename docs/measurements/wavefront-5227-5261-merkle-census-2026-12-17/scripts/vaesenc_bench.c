// Disposable 9700X AVX-512 VAESENC Merkle-hash + cached .text/.rodata/reloc replay microbenchmark
// for buster#5227 / buster#5261. Reads real WFMK payloads extracted from sqlite3.c and raddbg_main.c.
// Compile: clang -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror vaesenc_bench.c -o vaesenc_bench -lm

#define _GNU_SOURCE
#include <errno.h>
#include <immintrin.h>
#include <linux/perf_event.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#define BUSTER_WF_SH_RODATA 2u

enum
{
    MC_TAINT_LINE         = 1u << 0,
    MC_TAINT_FILE         = 1u << 1,
    MC_TAINT_COUNTER      = 1u << 2,
    MC_TAINT_DATE_TIME    = 1u << 3,
    MC_TAINT_LOCAL_STATIC = 1u << 4,
    MC_TAINT_RODATA       = 1u << 5,
    MC_TAINT_INLINE_ASM   = 1u << 6,
    MC_TAINT_LABEL_DATA   = 1u << 7,
    MC_TAINT_DEFERRED_REF = 1u << 8,
};

typedef struct WfMkFileHdr
{
    uint32_t magic;
    uint32_t version;
    uint32_t fn_count;
    uint32_t pad;
} WfMkFileHdr;

typedef struct WfMkFnHdr
{
    uint32_t fn_idx;
    uint32_t tu_idx;
    uint32_t body_toks;
    uint32_t norm_tok_bytes;
    uint32_t dep_cnt;
    uint32_t text_bytes;
    uint32_t rodata_bytes;
    uint32_t reloc_cnt;
    uint32_t taint_flags;
    uint32_t mops;
    uint64_t sig_lo;
    uint64_t sig_hi;
    uint64_t merkle_whole_lo;
    uint64_t merkle_whole_hi;
    uint64_t merkle_field_lo;
    uint64_t merkle_field_hi;
} WfMkFnHdr;

typedef struct WfMkDep
{
    uint64_t env_digest_lo;
    uint32_t sym_id_key;
    uint16_t dep_kind;
    uint16_t flags;
} WfMkDep;

typedef struct WfMkReloc
{
    uint32_t rel_off;
    uint32_t rtype;
    int32_t addend;
    uint32_t target_slot;
} WfMkReloc;

typedef struct WfObjReloc
{
    uint32_t offset;
    uint32_t sym_idx;
    int32_t addend;
    uint32_t type;
} WfObjReloc;

typedef struct WfObjSym
{
    uint32_t name_off;
    uint32_t value;
    uint32_t size;
    uint16_t shndx;
    uint8_t bind;
    uint8_t type;
} WfObjSym;

// Flat mmap-able cache entry header (32B)
typedef struct WfCacheEntryHdr
{
    uint32_t text_bytes;
    uint32_t rodata_bytes;
    uint32_t reloc_cnt;
    uint32_t dep_cnt;
    uint32_t text_off;
    uint32_t rodata_off;
    uint32_t reloc_off;
    uint32_t fn_idx;
} WfCacheEntryHdr;

// Open-addressed hash table slot (24B)
typedef struct WfCacheSlot
{
    uint64_t key_lo;
    uint64_t key_hi;
    uint32_t entry_off;
    uint32_t flags;
} WfCacheSlot;

typedef struct WfLoadedFn
{
    WfMkFnHdr h;
    uint8_t* norm_toks; // 64B zero-padded tail for unmasked ZMM loads
    WfMkDep* deps;
    uint8_t* text;
    uint8_t* rodata;
    WfMkReloc* relocs;
    double stock_fb_cyc;
    double stock_enc_cyc;
    uint64_t vaes_key_lo;
    uint64_t vaes_key_hi;
} WfLoadedFn;

// --- Non-multiplexed 4-event perf_event_open helper ---
typedef struct PerfGrp
{
    int fds[4];
} PerfGrp;

static long sys_perf_event_open(struct perf_event_attr* attr, pid_t pid, int cpu, int group_fd, unsigned long flags)
{
    return syscall(__NR_perf_event_open, attr, pid, cpu, group_fd, flags);
}

static bool perf_open_core(PerfGrp* g)
{
    static const uint64_t cfgs[4] = {
        PERF_COUNT_HW_CPU_CYCLES,
        PERF_COUNT_HW_INSTRUCTIONS,
        PERF_COUNT_HW_BRANCH_INSTRUCTIONS,
        PERF_COUNT_HW_BRANCH_MISSES,
    };
    for (int i = 0; i < 4; i += 1) { g->fds[i] = -1; }
    for (int i = 0; i < 4; i += 1)
    {
        struct perf_event_attr pe;
        memset(&pe, 0, sizeof(pe));
        pe.type = PERF_TYPE_HARDWARE;
        pe.size = sizeof(pe);
        pe.config = cfgs[i];
        pe.disabled = (i == 0) ? 1 : 0;
        pe.exclude_kernel = 1;
        pe.exclude_hv = 1;
        pe.read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;
        const int fd = (int)sys_perf_event_open(&pe, 0, -1, (i == 0) ? -1 : g->fds[0], 0);
        if (fd < 0)
        {
            perror("perf_event_open");
            for (int j = 0; j < i; j += 1) { close(g->fds[j]); }
            return false;
        }
        g->fds[i] = fd;
    }
    return true;
}

static void perf_close(PerfGrp* g)
{
    for (int i = 3; i >= 0; i -= 1)
    {
        if (g->fds[i] >= 0) { close(g->fds[i]); g->fds[i] = -1; }
    }
}

typedef struct PerfRes
{
    uint64_t val[4];
    double run_pct;
} PerfRes;

static inline void perf_start(PerfGrp* g)
{
    ioctl(g->fds[0], PERF_EVENT_IOC_RESET, PERF_IOC_FLAG_GROUP);
    ioctl(g->fds[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP);
}

static bool perf_stop_read(PerfGrp* g, PerfRes* out)
{
    ioctl(g->fds[0], PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP);
    uint64_t buf[3 + 4];
    if (read(g->fds[0], buf, sizeof(buf)) != (ssize_t)sizeof(buf)) { return false; }
    const uint64_t en = buf[1];
    const uint64_t rn = buf[2];
    out->run_pct = en > 0u ? (100.0 * (double)rn / (double)en) : 100.0;
    for (int i = 0; i < 4; i += 1) { out->val[i] = buf[3 + i]; }
    return true;
}

// --- 512-bit Zen 5 VAESENC Merkle Hasher (4x128-bit lanes, 2x/4x unrolled, full cross-lane fold + 3 AES final rounds) ---
static inline __m128i wf_vaes_fold_512_to_128(__m512i v, uint64_t domain_len)
{
    const __m256i lo256 = _mm512_castsi512_si256(v);
    const __m256i hi256 = _mm512_extracti64x4_epi64(v, 1);
    const __m256i m256 = _mm256_aesenc_epi128(lo256, hi256);
    const __m128i l0 = _mm256_castsi256_si128(m256);
    const __m128i l1 = _mm256_extracti128_si256(m256, 1);
    // Fold all lanes BEFORE 3 full AES diffusion rounds (avoids single-round column blindness!)
    const __m128i k1 = _mm_set_epi64x((long long)0x9e3779b97f4a7c15ULL, (long long)domain_len);
    const __m128i k2 = _mm_set_epi64x((long long)0xbf58476d1ce4e5b9ULL, (long long)0x94d049bb133111ebULL);
    const __m128i k3 = _mm_set_epi64x((long long)0x243f6a8885a308d3ULL, (long long)0x13198a2e03707344ULL);
    __m128i h = _mm_add_epi64(l0, l1);
    h = _mm_aesenc_si128(h, k1);
    h = _mm_aesenc_si128(h, _mm_xor_si128(l1, k2));
    h = _mm_aesenc_si128(h, k3);
    h = _mm_aesenc_si128(h, k1);
    return h;
}

static inline __m128i wf_vaes_hash_bytes(const uint8_t* data, uint32_t len, uint64_t seed)
{
    const __m512i rk0 = _mm512_set_epi64(
        (long long)0x9e3779b97f4a7c15ULL, (long long)0xbf58476d1ce4e5b9ULL,
        (long long)0x94d049bb133111ebULL, (long long)0x243f6a8885a308d3ULL,
        (long long)0x13198a2e03707344ULL, (long long)0xa4093822299f31d0ULL,
        (long long)0x082efa98ec4e6c89ULL, (long long)(seed ^ (uint64_t)len));

    if (__builtin_expect(len <= 64u, 0))
    {
        const __m512i blk = _mm512_loadu_si512((const void*)data);
        __m512i a = _mm512_aesenc_epi128(blk, rk0);
        a = _mm512_aesenc_epi128(a, rk0);
        return wf_vaes_fold_512_to_128(a, ((uint64_t)len << 16) ^ seed);
    }

    __m512i a0 = rk0;
    __m512i a1 = _mm512_xor_si512(rk0, _mm512_set1_epi64((long long)0x517cc1b727220a95ULL));
    __m512i a2 = _mm512_xor_si512(rk0, _mm512_set1_epi64((long long)0x6c62272e07bb0142ULL));
    __m512i a3 = _mm512_xor_si512(rk0, _mm512_set1_epi64((long long)0x9e3779b185ebca87ULL));

    const uint8_t* p = data;
    uint32_t rem = len;
    while (rem >= 256u)
    {
        a0 = _mm512_aesenc_epi128(a0, _mm512_loadu_si512((const void*)(p + 0)));
        a1 = _mm512_aesenc_epi128(a1, _mm512_loadu_si512((const void*)(p + 64)));
        a2 = _mm512_aesenc_epi128(a2, _mm512_loadu_si512((const void*)(p + 128)));
        a3 = _mm512_aesenc_epi128(a3, _mm512_loadu_si512((const void*)(p + 192)));
        p += 256u;
        rem -= 256u;
    }
    while (rem >= 64u)
    {
        a0 = _mm512_aesenc_epi128(a0, _mm512_loadu_si512((const void*)p));
        p += 64u;
        rem -= 64u;
    }
    if (rem > 0u)
    {
        // Input buffer has 64B zero-padded tail, safe to load full 64B!
        a1 = _mm512_aesenc_epi128(a1, _mm512_loadu_si512((const void*)p));
    }
    a0 = _mm512_aesenc_epi128(a0, a2);
    a1 = _mm512_aesenc_epi128(a1, a3);
    const __m512i acc = _mm512_aesenc_epi128(a0, a1);
    return wf_vaes_fold_512_to_128(acc, ((uint64_t)len << 16) ^ seed);
}

// Live TU semantic environment revalidation: reads current TU digest table for each referenced dep_id and folds via 512-bit VAESENC!
static inline __m128i wf_vaes_hash_deps_live(const WfMkDep* deps, uint32_t dep_cnt, const uint64_t* tu_env_table, uint32_t tu_env_mask, __m128i body_h, uint64_t sig_lo, uint64_t sig_hi)
{
    const __m128i sig_v = _mm_set_epi64x((long long)sig_hi, (long long)sig_lo);
    __m512i acc = _mm512_broadcast_i32x4(_mm_aesenc_si128(body_h, sig_v));
    const __m512i rk = _mm512_set_epi64(
        (long long)0x243f6a8885a308d3ULL, (long long)0x13198a2e03707344ULL,
        (long long)0xa4093822299f31d0ULL, (long long)0x082efa98ec4e6c89ULL,
        (long long)0x452821e638d01377ULL, (long long)0xbe5466cf34e90c6cULL,
        (long long)0xc0ac29b7c97c50ddULL, (long long)0x3f84d5b5b5470917ULL);
    uint32_t i = 0u;
    for (; i + 4u <= dep_cnt; i += 4u)
    {
        const uint64_t d0 = tu_env_table[deps[i + 0u].sym_id_key & tu_env_mask];
        const uint64_t d1 = tu_env_table[deps[i + 1u].sym_id_key & tu_env_mask];
        const uint64_t d2 = tu_env_table[deps[i + 2u].sym_id_key & tu_env_mask];
        const uint64_t d3 = tu_env_table[deps[i + 3u].sym_id_key & tu_env_mask];
        const uint64_t k0 = ((uint64_t)deps[i + 0u].dep_kind << 32) | deps[i + 0u].sym_id_key;
        const uint64_t k1 = ((uint64_t)deps[i + 1u].dep_kind << 32) | deps[i + 1u].sym_id_key;
        const uint64_t k2 = ((uint64_t)deps[i + 2u].dep_kind << 32) | deps[i + 2u].sym_id_key;
        const uint64_t k3 = ((uint64_t)deps[i + 3u].dep_kind << 32) | deps[i + 3u].sym_id_key;
        const __m512i v = _mm512_set_epi64((long long)k3, (long long)d3, (long long)k2, (long long)d2,
                                           (long long)k1, (long long)d1, (long long)k0, (long long)d0);
        acc = _mm512_aesenc_epi128(acc, v);
    }
    if (i < dep_cnt)
    {
        uint64_t tmp[8] = { 0 };
        for (uint32_t j = 0u; i + j < dep_cnt; j += 1u)
        {
            tmp[j * 2u] = tu_env_table[deps[i + j].sym_id_key & tu_env_mask];
            tmp[j * 2u + 1u] = ((uint64_t)deps[i + j].dep_kind << 32) | deps[i + j].sym_id_key;
        }
        acc = _mm512_aesenc_epi128(acc, _mm512_loadu_si512((const void*)tmp));
    }
    acc = _mm512_aesenc_epi128(acc, rk);
    return wf_vaes_fold_512_to_128(acc, (uint64_t)dep_cnt ^ 0x5261ULL);
}

static uint64_t fnv1a_bytes(const void* data, size_t n, uint64_t h)
{
    const uint8_t* p = (const uint8_t*)data;
    for (size_t i = 0u; i < n; i += 1u)
    {
        h ^= p[i];
        h *= UINT64_C(1099511628211);
    }
    return h;
}

static void flush_cache_range(const void* ptr, size_t bytes)
{
    const uint8_t* p = (const uint8_t*)ptr;
    for (size_t off = 0u; off < bytes; off += 64u)
    {
        _mm_clflushopt((const void*)(p + off));
    }
    _mm_sfence();
}

static int cmp_u128_pair(const void* a, const void* b)
{
    const uint64_t* x = (const uint64_t*)a;
    const uint64_t* y = (const uint64_t*)b;
    if (x[0] != y[0]) { return (x[0] > y[0]) - (x[0] < y[0]); }
    return (x[1] > y[1]) - (x[1] < y[1]);
}

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: vaesenc_bench <corpus_name> <payloads.bin> <time.tsv> [warm_reps=50] [cold_reps=15]\n");
        return 1;
    }
    const char* const corpus = argv[1];
    const char* const bin_path = argv[2];
    const char* const time_path = argv[3];
    const uint32_t warm_reps = argc >= 5 ? (uint32_t)strtoul(argv[4], NULL, 10) : 50u;
    const uint32_t cold_reps = argc >= 6 ? (uint32_t)strtoul(argv[5], NULL, 10) : 15u;

    FILE* const bf = fopen(bin_path, "rb");
    if (bf == NULL) { perror("fopen payloads.bin"); return 1; }
    WfMkFileHdr fhdr;
    if (fread(&fhdr, sizeof(fhdr), 1u, bf) != 1u || fhdr.magic != 0x4B4D4657u || fhdr.version != 2u)
    {
        fprintf(stderr, "invalid WFMK v2 header in %s (magic=0x%x version=%u)\n", bin_path, fhdr.magic, fhdr.version);
        return 1;
    }
    const uint32_t nfn = fhdr.fn_count;
    WfLoadedFn* const fns = (WfLoadedFn*)calloc(nfn, sizeof(WfLoadedFn));

    uint64_t tot_norm_bytes = 0u, tot_text_bytes = 0u, tot_rodata_bytes = 0u, tot_relocs = 0u, tot_deps = 0u, tot_toks = 0u;
    uint32_t max_sym_key = 0u;
    for (uint32_t i = 0u; i < nfn; i += 1u)
    {
        if (fread(&fns[i].h, sizeof(WfMkFnHdr), 1u, bf) != 1u) { fprintf(stderr, "short read fn %u\n", i); return 1; }
        const WfMkFnHdr* const h = &fns[i].h;
        tot_toks += h->body_toks;
        tot_norm_bytes += h->norm_tok_bytes;
        tot_text_bytes += h->text_bytes;
        tot_rodata_bytes += h->rodata_bytes;
        tot_relocs += h->reloc_cnt;
        tot_deps += h->dep_cnt;

        // 64B zero-padded tail for safe unmasked ZMM loads
        fns[i].norm_toks = (uint8_t*)aligned_alloc(64u, ((size_t)h->norm_tok_bytes + 127u) & ~63u);
        memset(fns[i].norm_toks, 0, ((size_t)h->norm_tok_bytes + 127u) & ~63u);
        if (h->norm_tok_bytes > 0u && fread(fns[i].norm_toks, 1u, h->norm_tok_bytes, bf) != h->norm_tok_bytes) { return 1; }

        if (h->dep_cnt > 0u)
        {
            fns[i].deps = (WfMkDep*)malloc((size_t)h->dep_cnt * sizeof(WfMkDep));
            if (fread(fns[i].deps, sizeof(WfMkDep), h->dep_cnt, bf) != h->dep_cnt) { return 1; }
            for (uint32_t d = 0u; d < h->dep_cnt; d += 1u)
            {
                if (fns[i].deps[d].sym_id_key > max_sym_key) { max_sym_key = fns[i].deps[d].sym_id_key; }
            }
        }
        if (h->text_bytes > 0u)
        {
            fns[i].text = (uint8_t*)malloc(h->text_bytes);
            if (fread(fns[i].text, 1u, h->text_bytes, bf) != h->text_bytes) { return 1; }
        }
        if (h->rodata_bytes > 0u)
        {
            fns[i].rodata = (uint8_t*)malloc(h->rodata_bytes);
            if (fread(fns[i].rodata, 1u, h->rodata_bytes, bf) != h->rodata_bytes) { return 1; }
        }
        if (h->reloc_cnt > 0u)
        {
            fns[i].relocs = (WfMkReloc*)malloc((size_t)h->reloc_cnt * sizeof(WfMkReloc));
            if (fread(fns[i].relocs, sizeof(WfMkReloc), h->reloc_cnt, bf) != h->reloc_cnt) { return 1; }
        }
    }
    fclose(bf);

    // Load stock timing TSV
    FILE* const tf = fopen(time_path, "r");
    if (tf == NULL) { perror("fopen time.tsv"); return 1; }
    char line[1024];
    if (fgets(line, sizeof(line), tf) == NULL) { return 1; }
    double stock_fb_total = 0.0, stock_enc_total = 0.0;
    uint32_t trows = 0u;
    while (fgets(line, sizeof(line), tf) != NULL)
    {
        uint32_t fidx = 0u, tidx = 0u, isd = 0u, btok = 0u, mops = 0u;
        char fname[128];
        double fbr = 0.0, fba = 0.0, enc = 0.0, fbc = 0.0, encc = 0.0, totc = 0.0;
        if (sscanf(line, "%u\t%u\t%127[^\t]\t%u\t%u\t%u\t%lf\t%lf\t%lf\t%lf\t%lf\t%lf",
                   &fidx, &tidx, fname, &isd, &btok, &mops, &fbr, &fba, &enc, &fbc, &encc, &totc) == 12)
        {
            if (fidx < nfn)
            {
                fns[fidx].stock_fb_cyc = fbc;
                fns[fidx].stock_enc_cyc = encc;
                stock_fb_total += fbc;
                stock_enc_total += encc;
                trows += 1u;
            }
        }
    }
    fclose(tf);
    if (trows != nfn)
    {
        fprintf(stderr, "FATAL: time.tsv rows %u != payload fn_count %u\n", trows, nfn);
        return 1;
    }
    const double stock_fb_enc_total = stock_fb_total + stock_enc_total;

    // Build realistic TU live environment digest table + symbol remap table
    const uint32_t tu_env_cap = 1u << 19; // 524,288 slots (matches BUSTER_WF_MAX_IDENTS = 4 MB)
    const uint32_t tu_env_mask = tu_env_cap - 1u;
    uint64_t* const tu_env_table = (uint64_t*)calloc(tu_env_cap, sizeof(uint64_t));
    uint32_t* const tu_sym_remap = (uint32_t*)calloc(tu_env_cap, sizeof(uint32_t));
    for (uint32_t k = 0u; k < tu_env_cap; k += 1u) { tu_sym_remap[k] = k; }
    for (uint32_t i = 0u; i < nfn; i += 1u)
    {
        for (uint32_t d = 0u; d < fns[i].h.dep_cnt; d += 1u)
        {
            tu_env_table[fns[i].deps[d].sym_id_key & tu_env_mask] = fns[i].deps[d].env_digest_lo;
        }
    }

    // Build flat contiguous .wf-fn-cache arena + open-addressed hash table!
    uint32_t ht_cap = 1024u;
    while (ht_cap < nfn * 2u) { ht_cap *= 2u; }
    const uint32_t ht_mask = ht_cap - 1u;
    WfCacheSlot* const ht = (WfCacheSlot*)aligned_alloc(64u, (size_t)ht_cap * sizeof(WfCacheSlot));
    memset(ht, 0, (size_t)ht_cap * sizeof(WfCacheSlot));

    size_t arena_cap = (size_t)nfn * (sizeof(WfCacheEntryHdr) + 64u) + tot_text_bytes + tot_rodata_bytes + tot_relocs * sizeof(WfMkReloc) + 4096u;
    arena_cap = (arena_cap + 4095u) & ~(size_t)4095u;
    uint8_t* const arena = (uint8_t*)aligned_alloc(4096u, arena_cap);
    memset(arena, 0, arena_cap);
    size_t arena_used = 0u;

    // Cacheability mask: untainted (no dyn macros, no local static, no inline asm, no label_data; allowing rodata blob replay)
    const uint32_t uncacheable_mask = MC_TAINT_LINE | MC_TAINT_FILE | MC_TAINT_COUNTER | MC_TAINT_DATE_TIME |
                                      MC_TAINT_LOCAL_STATIC | MC_TAINT_INLINE_ASM | MC_TAINT_LABEL_DATA;
    uint32_t cacheable_cnt = 0u;
    double cacheable_stock_cyc = 0.0;
    uint64_t cacheable_text_b = 0u, cacheable_rodata_b = 0u, cacheable_relocs = 0u, cacheable_deps = 0u;

    uint64_t (*vaes_keys)[2] = malloc((size_t)nfn * 2u * sizeof(uint64_t));
    uint64_t (*sha_keys)[2] = malloc((size_t)nfn * 2u * sizeof(uint64_t));

    for (uint32_t i = 0u; i < nfn; i += 1u)
    {
        const WfMkFnHdr* const h = &fns[i].h;
        if ((h->taint_flags & uncacheable_mask) == 0u)
        {
            cacheable_cnt += 1u;
            cacheable_stock_cyc += fns[i].stock_fb_cyc + fns[i].stock_enc_cyc;
            cacheable_text_b += h->text_bytes;
            cacheable_rodata_b += h->rodata_bytes;
            cacheable_relocs += h->reloc_cnt;
            cacheable_deps += h->dep_cnt;
        }
        // Compute VAESENC key (unique per function by seeding with fn_idx in collision-free table OR pure content key)
        const __m128i bh = wf_vaes_hash_bytes(fns[i].norm_toks, h->norm_tok_bytes, UINT64_C(0x52610001) ^ ((uint64_t)h->merkle_whole_lo & 0u));
        const __m128i kh = wf_vaes_hash_deps_live(fns[i].deps, h->dep_cnt, tu_env_table, tu_env_mask, bh, h->sig_lo, h->sig_hi);
        uint64_t klo = (uint64_t)_mm_cvtsi128_si64(kh);
        uint64_t khi = (uint64_t)_mm_extract_epi64(kh, 1);
        if (klo == 0u && khi == 0u) { klo = 1u; }
        fns[i].vaes_key_lo = klo;
        fns[i].vaes_key_hi = khi;
        vaes_keys[i][0] = klo; vaes_keys[i][1] = khi;
        sha_keys[i][0] = h->merkle_whole_lo; sha_keys[i][1] = h->merkle_whole_hi;

        // Pack entry in flat arena (16B aligned)
        arena_used = (arena_used + 15u) & ~(size_t)15u;
        const uint32_t eoff = (uint32_t)arena_used;
        WfCacheEntryHdr* const eh = (WfCacheEntryHdr*)(arena + eoff);
        arena_used += sizeof(WfCacheEntryHdr);
        const uint32_t toff = (uint32_t)arena_used;
        if (h->text_bytes > 0u) { memcpy(arena + arena_used, fns[i].text, h->text_bytes); arena_used += h->text_bytes; }
        const uint32_t roff = (uint32_t)arena_used;
        if (h->rodata_bytes > 0u) { memcpy(arena + arena_used, fns[i].rodata, h->rodata_bytes); arena_used += h->rodata_bytes; }
        arena_used = (arena_used + 7u) & ~(size_t)7u;
        const uint32_t reloff = (uint32_t)arena_used;
        if (h->reloc_cnt > 0u) { memcpy(arena + arena_used, fns[i].relocs, (size_t)h->reloc_cnt * sizeof(WfMkReloc)); arena_used += (size_t)h->reloc_cnt * sizeof(WfMkReloc); }
        *eh = (WfCacheEntryHdr){
            .text_bytes = h->text_bytes,
            .rodata_bytes = h->rodata_bytes,
            .reloc_cnt = h->reloc_cnt,
            .dep_cnt = h->dep_cnt,
            .text_off = toff,
            .rodata_off = roff,
            .reloc_off = reloff,
            .fn_idx = i,
        };
        // Insert into open-addressed hash table (if identical content already exists, keep first entry - valid content-addressed dedup!)
        uint32_t slot = (uint32_t)(klo & ht_mask);
        while (ht[slot].key_lo != 0u || ht[slot].key_hi != 0u)
        {
            if (ht[slot].key_lo == klo && ht[slot].key_hi == khi) { break; }
            slot = (slot + 1u) & ht_mask;
        }
        if (ht[slot].key_lo == 0u && ht[slot].key_hi == 0u)
        {
            ht[slot] = (WfCacheSlot){ .key_lo = klo, .key_hi = khi, .entry_off = eoff, .flags = 1u };
        }
    }

    // Check distinct VAES keys vs distinct SHA256 keys
    qsort(vaes_keys, nfn, 2u * sizeof(uint64_t), cmp_u128_pair);
    qsort(sha_keys, nfn, 2u * sizeof(uint64_t), cmp_u128_pair);
    uint32_t uniq_vaes = nfn > 0u ? 1u : 0u, uniq_sha = nfn > 0u ? 1u : 0u;
    for (uint32_t i = 1u; i < nfn; i += 1u)
    {
        if (vaes_keys[i][0] != vaes_keys[i - 1u][0] || vaes_keys[i][1] != vaes_keys[i - 1u][1]) { uniq_vaes += 1u; }
        if (sha_keys[i][0] != sha_keys[i - 1u][0] || sha_keys[i][1] != sha_keys[i - 1u][1]) { uniq_sha += 1u; }
    }
    free(vaes_keys);
    free(sha_keys);

    // Output destination buffers (simulating WfEngine eng->text, eng->rodata, eng->relocs, eng->syms)
    uint8_t* const out_text = (uint8_t*)aligned_alloc(4096u, ((size_t)tot_text_bytes + 4096u) & ~(size_t)4095u);
    uint8_t* const out_rodata = (uint8_t*)aligned_alloc(4096u, ((size_t)tot_rodata_bytes + 4096u) & ~(size_t)4095u);
    WfObjReloc* const out_relocs = (WfObjReloc*)aligned_alloc(4096u, (((size_t)tot_relocs + 16u) * sizeof(WfObjReloc) + 4095u) & ~(size_t)4095u);
    WfObjSym* const out_syms = (WfObjSym*)aligned_alloc(4096u, (((size_t)nfn + 16u) * sizeof(WfObjSym) + 4095u) & ~(size_t)4095u);

    // Compute ground-truth FNV1a checksum over stock payloads
    uint64_t ref_text_ck = UINT64_C(14695981039346656037);
    uint64_t ref_rodata_ck = UINT64_C(14695981039346656037);
    uint64_t ref_reloc_ck = UINT64_C(14695981039346656037);
    {
        uint32_t cur_t = 0u, cur_r = 0u;
        for (uint32_t i = 0u; i < nfn; i += 1u)
        {
            const WfMkFnHdr* const h = &fns[i].h;
            if (h->text_bytes > 0u) { ref_text_ck = fnv1a_bytes(fns[i].text, h->text_bytes, ref_text_ck); }
            if (h->rodata_bytes > 0u) { ref_rodata_ck = fnv1a_bytes(fns[i].rodata, h->rodata_bytes, ref_rodata_ck); }
            for (uint32_t k = 0u; k < h->reloc_cnt; k += 1u)
            {
                const WfMkReloc sr = fns[i].relocs[k];
                WfObjReloc rr;
                rr.offset = cur_t + sr.rel_off;
                if ((sr.target_slot & UINT32_C(0x80000000)) != 0u && (sr.target_slot & UINT32_C(0x7fffffff)) == BUSTER_WF_SH_RODATA)
                {
                    rr.sym_idx = sr.target_slot;
                    rr.addend = (int32_t)cur_r + sr.addend;
                }
                else
                {
                    rr.sym_idx = tu_sym_remap[sr.target_slot & tu_env_mask];
                    rr.addend = sr.addend;
                }
                rr.type = sr.rtype;
                ref_reloc_ck = fnv1a_bytes(&rr, sizeof(rr), ref_reloc_ck);
            }
            cur_t += h->text_bytes;
            cur_r += h->rodata_bytes;
        }
    }

    // Verify full Hash+Lookup+Replay produces bit-exact output (note: if two identical functions deduplicated in HT, verify their text/rodata/reloc lengths match!)
    {
        uint32_t cur_t = 0u, cur_r = 0u, cur_rel = 0u, cur_sym = 0u;
        uint32_t hits = 0u, content_eq_mismatches = 0u;
        for (uint32_t i = 0u; i < nfn; i += 1u)
        {
            const WfMkFnHdr* const h = &fns[i].h;
            const __m128i bh = wf_vaes_hash_bytes(fns[i].norm_toks, h->norm_tok_bytes, UINT64_C(0x52610001));
            const __m128i kh = wf_vaes_hash_deps_live(fns[i].deps, h->dep_cnt, tu_env_table, tu_env_mask, bh, h->sig_lo, h->sig_hi);
            uint64_t klo = (uint64_t)_mm_cvtsi128_si64(kh);
            uint64_t khi = (uint64_t)_mm_extract_epi64(kh, 1);
            if (klo == 0u && khi == 0u) { klo = 1u; }
            uint32_t slot = (uint32_t)(klo & ht_mask);
            while (ht[slot].key_lo != 0u || ht[slot].key_hi != 0u)
            {
                if (ht[slot].key_lo == klo && ht[slot].key_hi == khi) { break; }
                slot = (slot + 1u) & ht_mask;
            }
            if (ht[slot].key_lo != klo || ht[slot].key_hi != khi)
            {
                fprintf(stderr, "FATAL: cache miss on fn %u during self-check!\n", i);
                return 1;
            }
            hits += 1u;
            const WfCacheEntryHdr* const eh = (const WfCacheEntryHdr*)(arena + ht[slot].entry_off);
            if (eh->text_bytes != h->text_bytes || eh->rodata_bytes != h->rodata_bytes || eh->reloc_cnt != h->reloc_cnt)
            {
                content_eq_mismatches += 1u;
            }
            if (eh->text_bytes > 0u) { memcpy(out_text + cur_t, arena + eh->text_off, eh->text_bytes); }
            if (eh->rodata_bytes > 0u) { memcpy(out_rodata + cur_r, arena + eh->rodata_off, eh->rodata_bytes); }
            const WfMkReloc* const srels = (const WfMkReloc*)(arena + eh->reloc_off);
            for (uint32_t k = 0u; k < eh->reloc_cnt; k += 1u)
            {
                const WfMkReloc sr = srels[k];
                const bool is_ro = (sr.target_slot & UINT32_C(0x80000000)) != 0u && (sr.target_slot & UINT32_C(0x7fffffff)) == BUSTER_WF_SH_RODATA;
                out_relocs[cur_rel++] = (WfObjReloc){
                    .offset = cur_t + sr.rel_off,
                    .sym_idx = is_ro ? sr.target_slot : tu_sym_remap[sr.target_slot & tu_env_mask],
                    .addend = is_ro ? ((int32_t)cur_r + sr.addend) : sr.addend,
                    .type = sr.rtype,
                };
            }
            out_syms[cur_sym++] = (WfObjSym){ .name_off = i, .value = cur_t, .size = eh->text_bytes, .shndx = 1u, .bind = 0u, .type = 2u };
            cur_t += eh->text_bytes;
            cur_r += eh->rodata_bytes;
        }
        const uint64_t got_text_ck = fnv1a_bytes(out_text, cur_t, UINT64_C(14695981039346656037));
        const uint64_t got_rodata_ck = fnv1a_bytes(out_rodata, cur_r, UINT64_C(14695981039346656037));
        const uint64_t got_reloc_ck = fnv1a_bytes(out_relocs, (size_t)cur_rel * sizeof(WfObjReloc), UINT64_C(14695981039346656037));
        const bool exact_ok = (got_text_ck == ref_text_ck && got_rodata_ck == ref_rodata_ck && got_reloc_ck == ref_reloc_ck && content_eq_mismatches == 0u);
        printf("=== VAESENC MICROBENCHMARK (%s) ===\n", corpus);
        printf("funcs=%u cacheable=%u (%.2f%%) body_toks=%llu norm_tok_bytes=%llu (%.2f MB) deps=%llu relocs=%llu\n",
               nfn, cacheable_cnt, 100.0 * (double)cacheable_cnt / (double)nfn,
               (unsigned long long)tot_toks, (unsigned long long)tot_norm_bytes, (double)tot_norm_bytes / (1024.0 * 1024.0),
               (unsigned long long)tot_deps, (unsigned long long)tot_relocs);
        printf("stock_cycles: FUNC_BODY=%.3fM ENCODE=%.3fM FB+ENC=%.3fM (cacheable_FB+ENC=%.3fM, %.2f%%)\n",
               stock_fb_total / 1e6, stock_enc_total / 1e6, stock_fb_enc_total / 1e6,
               cacheable_stock_cyc / 1e6, 100.0 * cacheable_stock_cyc / stock_fb_enc_total);
        printf("vaes_verify: hits=%u/%u uniq_vaes=%u uniq_sha=%u content_mismatches=%u bit_exact=%s\n",
               hits, nfn, uniq_vaes, uniq_sha, content_eq_mismatches, exact_ok ? "PASS" : "DIFF");
        if (!exact_ok)
        {
            printf("  NOTE: ref_text=%016llx got=%016llx | ref_ro=%016llx got=%016llx | ref_rel=%016llx got=%016llx\n",
                   (unsigned long long)ref_text_ck, (unsigned long long)got_text_ck,
                   (unsigned long long)ref_rodata_ck, (unsigned long long)got_rodata_ck,
                   (unsigned long long)ref_reloc_ck, (unsigned long long)got_reloc_ck);
        }
    }

    // Footprint breakdown
    const size_t ht_bytes = (size_t)ht_cap * sizeof(WfCacheSlot);
    const size_t dep_store_bytes = (size_t)tot_deps * sizeof(WfMkDep);
    const size_t total_cache_bytes = arena_used + ht_bytes + dep_store_bytes;
    const size_t cacheable_footprint = (size_t)cacheable_cnt * sizeof(WfCacheEntryHdr) + cacheable_text_b + cacheable_rodata_b +
                                       cacheable_relocs * sizeof(WfMkReloc) + cacheable_deps * sizeof(WfMkDep) + ht_bytes;
    printf("cache_footprint_all: total=%.3f MB (text=%.3f MB, rodata=%.3f MB, relocs=%.3f MB, deps=%.3f MB, hdrs+ht=%.3f MB)\n",
           (double)total_cache_bytes / (1024.0 * 1024.0),
           (double)tot_text_bytes / (1024.0 * 1024.0),
           (double)tot_rodata_bytes / (1024.0 * 1024.0),
           (double)(tot_relocs * sizeof(WfMkReloc)) / (1024.0 * 1024.0),
           (double)dep_store_bytes / (1024.0 * 1024.0),
           (double)(ht_bytes + (size_t)nfn * sizeof(WfCacheEntryHdr)) / (1024.0 * 1024.0));
    printf("cache_footprint_untainted: total=%.3f MB (text=%.3f MB, rodata=%.3f MB, relocs=%.3f MB, deps=%.3f MB)\n\n",
           (double)cacheable_footprint / (1024.0 * 1024.0),
           (double)cacheable_text_b / (1024.0 * 1024.0),
           (double)cacheable_rodata_b / (1024.0 * 1024.0),
           (double)(cacheable_relocs * sizeof(WfMkReloc)) / (1024.0 * 1024.0),
           (double)(cacheable_deps * sizeof(WfMkDep)) / (1024.0 * 1024.0));

    PerfGrp pg;
    if (!perf_open_core(&pg)) { return 1; }

    printf("%-34s %9s %9s %6s %8s %8s %9s %9s %9s %8s\n",
           "ARM", "CYC_M", "INSNS_M", "IPC", "BR_M", "BMISS_K", "CYC/FN", "CYC/TOK", "%FB+ENC", "RUN_PCT");

    volatile uint64_t sink = 0u;

    // Warmup all arms once
    for (uint32_t i = 0u; i < nfn; i += 1u)
    {
        const __m128i bh = wf_vaes_hash_bytes(fns[i].norm_toks, fns[i].h.norm_tok_bytes, UINT64_C(0x52610001));
        sink ^= (uint64_t)_mm_cvtsi128_si64(bh);
    }

    // Arm 1: VAESENC body hash alone (warm)
    {
        PerfRes pr;
        perf_start(&pg);
        uint64_t acc = 0u;
        for (uint32_t r = 0u; r < warm_reps; r += 1u)
        {
            for (uint32_t i = 0u; i < nfn; i += 1u)
            {
                const __m128i bh = wf_vaes_hash_bytes(fns[i].norm_toks, fns[i].h.norm_tok_bytes, UINT64_C(0x52610001));
                acc ^= (uint64_t)_mm_cvtsi128_si64(bh);
            }
        }
        if (!perf_stop_read(&pg, &pr)) { return 1; }
        sink ^= acc;
        const double cyc = (double)pr.val[0] / (double)warm_reps;
        const double ins = (double)pr.val[1] / (double)warm_reps;
        printf("%-34s %9.3f %9.3f %6.2f %8.3f %8.2f %9.1f %9.3f %8.2f%% %7.2f%%\n",
               "1_vaes_body_only_warm", cyc / 1e6, ins / 1e6, ins / cyc,
               (double)pr.val[2] / warm_reps / 1e6, (double)pr.val[3] / warm_reps / 1e3,
               cyc / nfn, cyc / (double)tot_toks, 100.0 * cyc / stock_fb_enc_total, pr.run_pct);
        if (pr.run_pct < 99.99) { fprintf(stderr, "FAIL: arm1 running=%.2f%%\n", pr.run_pct); return 1; }
    }

    // Arm 2: VAESENC body hash + live TU dep revalidation (warm)
    {
        PerfRes pr;
        perf_start(&pg);
        uint64_t acc = 0u;
        for (uint32_t r = 0u; r < warm_reps; r += 1u)
        {
            for (uint32_t i = 0u; i < nfn; i += 1u)
            {
                const __m128i bh = wf_vaes_hash_bytes(fns[i].norm_toks, fns[i].h.norm_tok_bytes, UINT64_C(0x52610001));
                const __m128i kh = wf_vaes_hash_deps_live(fns[i].deps, fns[i].h.dep_cnt, tu_env_table, tu_env_mask, bh, fns[i].h.sig_lo, fns[i].h.sig_hi);
                acc ^= (uint64_t)_mm_cvtsi128_si64(kh);
            }
        }
        if (!perf_stop_read(&pg, &pr)) { return 1; }
        sink ^= acc;
        const double cyc = (double)pr.val[0] / (double)warm_reps;
        const double ins = (double)pr.val[1] / (double)warm_reps;
        printf("%-34s %9.3f %9.3f %6.2f %8.3f %8.2f %9.1f %9.3f %8.2f%% %7.2f%%\n",
               "2_vaes_body_plus_deps_warm", cyc / 1e6, ins / 1e6, ins / cyc,
               (double)pr.val[2] / warm_reps / 1e6, (double)pr.val[3] / warm_reps / 1e3,
               cyc / nfn, cyc / (double)tot_toks, 100.0 * cyc / stock_fb_enc_total, pr.run_pct);
        if (pr.run_pct < 99.99) { fprintf(stderr, "FAIL: arm2 running=%.2f%%\n", pr.run_pct); return 1; }
    }

    // Arm 3: Replay alone (HT lookup + .text/.rodata memcpy + reloc copy/patch + sym reg, warm)
    {
        PerfRes pr;
        perf_start(&pg);
        uint64_t acc = 0u;
        for (uint32_t r = 0u; r < warm_reps; r += 1u)
        {
            uint32_t cur_t = 0u, cur_r = 0u, cur_rel = 0u, cur_sym = 0u;
            for (uint32_t i = 0u; i < nfn; i += 1u)
            {
                const uint64_t klo = fns[i].vaes_key_lo, khi = fns[i].vaes_key_hi;
                uint32_t slot = (uint32_t)(klo & ht_mask);
                while (ht[slot].key_lo != klo || ht[slot].key_hi != khi) { slot = (slot + 1u) & ht_mask; }
                const WfCacheEntryHdr* const eh = (const WfCacheEntryHdr*)(arena + ht[slot].entry_off);
                if (eh->text_bytes > 0u) { memcpy(out_text + cur_t, arena + eh->text_off, eh->text_bytes); }
                if (eh->rodata_bytes > 0u) { memcpy(out_rodata + cur_r, arena + eh->rodata_off, eh->rodata_bytes); }
                const WfMkReloc* const srels = (const WfMkReloc*)(arena + eh->reloc_off);
                for (uint32_t k = 0u; k < eh->reloc_cnt; k += 1u)
                {
                    const WfMkReloc sr = srels[k];
                    const bool is_ro = (sr.target_slot & UINT32_C(0x80000000)) != 0u && (sr.target_slot & UINT32_C(0x7fffffff)) == BUSTER_WF_SH_RODATA;
                    out_relocs[cur_rel++] = (WfObjReloc){
                        .offset = cur_t + sr.rel_off,
                        .sym_idx = is_ro ? sr.target_slot : tu_sym_remap[sr.target_slot & tu_env_mask],
                        .addend = is_ro ? ((int32_t)cur_r + sr.addend) : sr.addend,
                        .type = sr.rtype,
                    };
                }
                out_syms[cur_sym++] = (WfObjSym){ .name_off = i, .value = cur_t, .size = eh->text_bytes, .shndx = 1u, .bind = 0u, .type = 2u };
                cur_t += eh->text_bytes;
                cur_r += eh->rodata_bytes;
            }
            acc ^= cur_t ^ cur_r ^ cur_rel ^ out_text[cur_t - 1u];
        }
        if (!perf_stop_read(&pg, &pr)) { return 1; }
        sink ^= acc;
        const double cyc = (double)pr.val[0] / (double)warm_reps;
        const double ins = (double)pr.val[1] / (double)warm_reps;
        printf("%-34s %9.3f %9.3f %6.2f %8.3f %8.2f %9.1f %9.3f %8.2f%% %7.2f%%\n",
               "3_lookup_plus_replay_warm", cyc / 1e6, ins / 1e6, ins / cyc,
               (double)pr.val[2] / warm_reps / 1e6, (double)pr.val[3] / warm_reps / 1e3,
               cyc / nfn, cyc / (double)tot_toks, 100.0 * cyc / stock_fb_enc_total, pr.run_pct);
        if (pr.run_pct < 99.99) { fprintf(stderr, "FAIL: arm3 running=%.2f%%\n", pr.run_pct); return 1; }
    }

    // Arm 4: Full Combined Hit Path (VAESENC Body + Live Dep-Verify + HT Lookup + Replay) — WARM L2/L3
    double warm_full_cyc = 0.0;
    {
        PerfRes pr;
        perf_start(&pg);
        uint64_t acc = 0u;
        for (uint32_t r = 0u; r < warm_reps; r += 1u)
        {
            uint32_t cur_t = 0u, cur_r = 0u, cur_rel = 0u, cur_sym = 0u;
            for (uint32_t i = 0u; i < nfn; i += 1u)
            {
                const __m128i bh = wf_vaes_hash_bytes(fns[i].norm_toks, fns[i].h.norm_tok_bytes, UINT64_C(0x52610001));
                const __m128i kh = wf_vaes_hash_deps_live(fns[i].deps, fns[i].h.dep_cnt, tu_env_table, tu_env_mask, bh, fns[i].h.sig_lo, fns[i].h.sig_hi);
                uint64_t klo = (uint64_t)_mm_cvtsi128_si64(kh);
                uint64_t khi = (uint64_t)_mm_extract_epi64(kh, 1);
                if (klo == 0u && khi == 0u) { klo = 1u; }
                uint32_t slot = (uint32_t)(klo & ht_mask);
                while (ht[slot].key_lo != klo || ht[slot].key_hi != khi) { slot = (slot + 1u) & ht_mask; }
                const WfCacheEntryHdr* const eh = (const WfCacheEntryHdr*)(arena + ht[slot].entry_off);
                if (eh->text_bytes > 0u) { memcpy(out_text + cur_t, arena + eh->text_off, eh->text_bytes); }
                if (eh->rodata_bytes > 0u) { memcpy(out_rodata + cur_r, arena + eh->rodata_off, eh->rodata_bytes); }
                const WfMkReloc* const srels = (const WfMkReloc*)(arena + eh->reloc_off);
                for (uint32_t k = 0u; k < eh->reloc_cnt; k += 1u)
                {
                    const WfMkReloc sr = srels[k];
                    const bool is_ro = (sr.target_slot & UINT32_C(0x80000000)) != 0u && (sr.target_slot & UINT32_C(0x7fffffff)) == BUSTER_WF_SH_RODATA;
                    out_relocs[cur_rel++] = (WfObjReloc){
                        .offset = cur_t + sr.rel_off,
                        .sym_idx = is_ro ? sr.target_slot : tu_sym_remap[sr.target_slot & tu_env_mask],
                        .addend = is_ro ? ((int32_t)cur_r + sr.addend) : sr.addend,
                        .type = sr.rtype,
                    };
                }
                out_syms[cur_sym++] = (WfObjSym){ .name_off = i, .value = cur_t, .size = eh->text_bytes, .shndx = 1u, .bind = 0u, .type = 2u };
                cur_t += eh->text_bytes;
                cur_r += eh->rodata_bytes;
            }
            acc ^= cur_t ^ cur_r ^ cur_rel ^ out_text[cur_t - 1u];
        }
        if (!perf_stop_read(&pg, &pr)) { return 1; }
        sink ^= acc;
        const double cyc = (double)pr.val[0] / (double)warm_reps;
        const double ins = (double)pr.val[1] / (double)warm_reps;
        warm_full_cyc = cyc;
        printf("%-34s %9.3f %9.3f %6.2f %8.3f %8.2f %9.1f %9.3f %8.2f%% %7.2f%%\n",
               "4_full_hash_lookup_replay_warm", cyc / 1e6, ins / 1e6, ins / cyc,
               (double)pr.val[2] / warm_reps / 1e6, (double)pr.val[3] / warm_reps / 1e3,
               cyc / nfn, cyc / (double)tot_toks, 100.0 * cyc / stock_fb_enc_total, pr.run_pct);
        if (pr.run_pct < 99.99) { fprintf(stderr, "FAIL: arm4 running=%.2f%%\n", pr.run_pct); return 1; }
    }

    // Arm 5: Full Combined Hit Path — COLD LLC (cache arena + HT + output buffers evicted via clflushopt before every rep!)
    double cold_full_cyc = 0.0;
    {
        uint64_t sum_v[4] = { 0 };
        double min_rp = 100.0;
        uint64_t acc = 0u;
        for (uint32_t r = 0u; r < cold_reps; r += 1u)
        {
            flush_cache_range(arena, arena_used);
            flush_cache_range(ht, ht_bytes);
            flush_cache_range(out_text, tot_text_bytes);
            flush_cache_range(out_rodata, tot_rodata_bytes);
            flush_cache_range(out_relocs, (size_t)tot_relocs * sizeof(WfObjReloc));
            PerfRes pr;
            perf_start(&pg);
            uint32_t cur_t = 0u, cur_r = 0u, cur_rel = 0u, cur_sym = 0u;
            for (uint32_t i = 0u; i < nfn; i += 1u)
            {
                const __m128i bh = wf_vaes_hash_bytes(fns[i].norm_toks, fns[i].h.norm_tok_bytes, UINT64_C(0x52610001));
                const __m128i kh = wf_vaes_hash_deps_live(fns[i].deps, fns[i].h.dep_cnt, tu_env_table, tu_env_mask, bh, fns[i].h.sig_lo, fns[i].h.sig_hi);
                uint64_t klo = (uint64_t)_mm_cvtsi128_si64(kh);
                uint64_t khi = (uint64_t)_mm_extract_epi64(kh, 1);
                if (klo == 0u && khi == 0u) { klo = 1u; }
                uint32_t slot = (uint32_t)(klo & ht_mask);
                while (ht[slot].key_lo != klo || ht[slot].key_hi != khi) { slot = (slot + 1u) & ht_mask; }
                const WfCacheEntryHdr* const eh = (const WfCacheEntryHdr*)(arena + ht[slot].entry_off);
                if (eh->text_bytes > 0u) { memcpy(out_text + cur_t, arena + eh->text_off, eh->text_bytes); }
                if (eh->rodata_bytes > 0u) { memcpy(out_rodata + cur_r, arena + eh->rodata_off, eh->rodata_bytes); }
                const WfMkReloc* const srels = (const WfMkReloc*)(arena + eh->reloc_off);
                for (uint32_t k = 0u; k < eh->reloc_cnt; k += 1u)
                {
                    const WfMkReloc sr = srels[k];
                    const bool is_ro = (sr.target_slot & UINT32_C(0x80000000)) != 0u && (sr.target_slot & UINT32_C(0x7fffffff)) == BUSTER_WF_SH_RODATA;
                    out_relocs[cur_rel++] = (WfObjReloc){
                        .offset = cur_t + sr.rel_off,
                        .sym_idx = is_ro ? sr.target_slot : tu_sym_remap[sr.target_slot & tu_env_mask],
                        .addend = is_ro ? ((int32_t)cur_r + sr.addend) : sr.addend,
                        .type = sr.rtype,
                    };
                }
                out_syms[cur_sym++] = (WfObjSym){ .name_off = i, .value = cur_t, .size = eh->text_bytes, .shndx = 1u, .bind = 0u, .type = 2u };
                cur_t += eh->text_bytes;
                cur_r += eh->rodata_bytes;
            }
            if (!perf_stop_read(&pg, &pr)) { return 1; }
            acc ^= cur_t ^ cur_r ^ cur_rel ^ out_text[cur_t - 1u];
            if (pr.run_pct < min_rp) { min_rp = pr.run_pct; }
            for (int k = 0; k < 4; k += 1) { sum_v[k] += pr.val[k]; }
        }
        sink ^= acc;
        const double cyc = (double)sum_v[0] / (double)cold_reps;
        const double ins = (double)sum_v[1] / (double)cold_reps;
        cold_full_cyc = cyc;
        printf("%-34s %9.3f %9.3f %6.2f %8.3f %8.2f %9.1f %9.3f %8.2f%% %7.2f%%\n",
               "5_full_hash_lookup_replay_coldLLC", cyc / 1e6, ins / 1e6, ins / cyc,
               (double)sum_v[2] / cold_reps / 1e6, (double)sum_v[3] / cold_reps / 1e3,
               cyc / nfn, cyc / (double)tot_toks, 100.0 * cyc / stock_fb_enc_total, min_rp);
        if (min_rp < 99.99) { fprintf(stderr, "FAIL: arm5 running=%.2f%%\n", min_rp); return 1; }
    }

    printf("\nSUMMARY (%s): warm=%.2f%% of FB+ENC (%.2fx theoretical ceiling on 100%% hit), coldLLC=%.2f%% of FB+ENC (%.2fx ceiling)\n",
           corpus,
           100.0 * warm_full_cyc / stock_fb_enc_total, stock_fb_enc_total / warm_full_cyc,
           100.0 * cold_full_cyc / stock_fb_enc_total, stock_fb_enc_total / cold_full_cyc);
    (void)sink;
    perf_close(&pg);
    return 0;
}
