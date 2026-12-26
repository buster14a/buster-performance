// WfOptSoAFunc and WfOptSoAModule come from the pinned B2 header.
enum path { STOCK, POST, EARLY, STOCK_EARLY, DIRECT, RESTORE };
static enum path mode;
static WfOptSoAModule cols;
static uint32_t path_rows[4];

static __attribute__((noinline)) void restore_rows(WfOptModule* mod, uint32_t fi)
{
    WfOptFunc* f = &mod->funcs[fi];
    WfOptSoAFunc* s = &cols.funcs[fi];
    f->insts = wf_opt_ir_arena_alloc(&mod->arena, f->inst_cap * sizeof(*f->insts), 64u);
    f->aux = wf_opt_ir_arena_alloc(&mod->arena, f->inst_cap * sizeof(*f->aux), 64u);
    if (!f->insts || !f->aux) abort();
    for (uint32_t i = 0; i < f->inst_count; ++i) {
        f->insts[i] = (WfOptInst){s->op[i], s->ty[i], s->flags[i], s->op0[i], s->op1[i], s->op2[i]};
        f->aux[i] = (WfOptInstAux){s->imm_u64[i], s->alias_id[i], s->meta[i]};
    }
}

static void begin_columns(const WfOptModule* mod)
{
    cols.base_mod = mod;
    if (!wf_opt_ir_arena_init(&cols.arena, 64u << 20)) abort();
    cols.funcs = wf_opt_ir_arena_alloc(&cols.arena, mod->func_cap * sizeof(*cols.funcs), 64u);
    if (!cols.funcs) abort();
}

static inline __m512i even_qwords(__m512i a, __m512i b)
{
    return _mm512_permutex2var_epi64(a, _mm512_setr_epi64(0,2,4,6,8,10,12,14), b);
}

static inline __m512i odd_qwords(__m512i a, __m512i b)
{
    return _mm512_permutex2var_epi64(a, _mm512_setr_epi64(1,3,5,7,9,11,13,15), b);
}

static inline __m512i even_words(__m512i a, __m512i b)
{
    return _mm512_permutex2var_epi32(a, _mm512_setr_epi32(0,2,4,6,8,10,12,14,16,18,20,22,24,26,28,30), b);
}

static inline __m512i odd_words(__m512i a, __m512i b)
{
    return _mm512_permutex2var_epi32(a, _mm512_setr_epi32(1,3,5,7,9,11,13,15,17,19,21,23,25,27,29,31), b);
}

// Identical index calculation to wf_opt_ssa_remap_bf, including invalid lanes.
static inline __m512i resolve(__m512i v, const uint32_t* map, uint32_t nd, uint32_t sentinel)
{
    const __m512i tag = _mm512_set1_epi32(BUSTER_WF_IR_SSA_READ_TAG);
    __m512i idx = _mm512_mask_add_epi32(v, _mm512_test_epi32_mask(v, tag),
                                         _mm512_andnot_si512(tag, v), _mm512_set1_epi32(nd));
    idx = _mm512_min_epu32(idx, _mm512_set1_epi32(sentinel));
    return _mm512_i32gather_epi32(idx, map, 4);
}

static inline __attribute__((always_inline)) void write_columns(
    WfOptSoAFunc* s, const WfOptInst* in, const WfOptInstAux* aux, uint32_t n,
    const uint32_t* map, uint32_t nd, uint32_t sentinel)
{
    uint32_t i = 0;
    for (; i + 16 <= n; i += 16) {
        const __m512i a = _mm512_loadu_si512(in+i), b = _mm512_loadu_si512(in+i+4);
        const __m512i c = _mm512_loadu_si512(in+i+8), d = _mm512_loadu_si512(in+i+12);
        const __m512i ab = even_qwords(a,b), cd = even_qwords(c,d);
        const __m512i ef = odd_qwords(a,b), gh = odd_qwords(c,d);
        const __m512i h = even_words(ab,cd);
        const __m512i x = odd_words(ab,cd), y = even_words(ef,gh), z = odd_words(ef,gh);
        _mm_storeu_si128((void*)(s->op+i), _mm512_cvtepi32_epi8(h));
        _mm_storeu_si128((void*)(s->ty+i), _mm512_cvtepi32_epi8(_mm512_srli_epi32(h, 8)));
        _mm256_storeu_si256((void*)(s->flags+i), _mm512_cvtepi32_epi16(_mm512_srli_epi32(h, 16)));
        _mm512_store_si512(s->op0+i, map ? resolve(x,map,nd,sentinel) : x);
        _mm512_store_si512(s->op1+i, map ? resolve(y,map,nd,sentinel) : y);
        _mm512_store_si512(s->op2+i, map ? resolve(z,map,nd,sentinel) : z);
        const __m512i u = _mm512_loadu_si512(aux+i), v = _mm512_loadu_si512(aux+i+4);
        const __m512i w = _mm512_loadu_si512(aux+i+8), t = _mm512_loadu_si512(aux+i+12);
        const __m512i uv = odd_qwords(u,v), wt = odd_qwords(w,t);
        _mm512_store_si512(s->imm_u64+i, even_qwords(u,v));
        _mm512_store_si512(s->imm_u64+i+8, even_qwords(w,t));
        _mm512_store_si512(s->alias_id+i, even_words(uv,wt));
        _mm512_store_si512(s->meta+i, odd_words(uv,wt));
    }
    for (; i < n; ++i) {
        s->op[i] = in[i].op;
        s->ty[i] = in[i].ty;
        s->flags[i] = in[i].flags;
        s->op0[i] = map ? wf_opt_ssa_remap_bf(map, nd, sentinel, in[i].op0) : in[i].op0;
        s->op1[i] = map ? wf_opt_ssa_remap_bf(map, nd, sentinel, in[i].op1) : in[i].op1;
        s->op2[i] = map ? wf_opt_ssa_remap_bf(map, nd, sentinel, in[i].op2) : in[i].op2;
        s->imm_u64[i] = aux[i].imm_u64;
        s->alias_id[i] = aux[i].alias_id;
        s->meta[i] = aux[i].meta;
    }
}

static __attribute__((noinline)) WfOptSoAFunc* publish(uint32_t fi, const WfOptFunc* fn, const uint32_t* map,
                                                      uint32_t nd, uint32_t sentinel, unsigned path)
{
    WfOptSoAFunc* s = cols.funcs + fi;
    uint32_t n = fn->inst_count;
    path_rows[path] += n;
    uint32_t p = n ? (n + 63u) & ~63u : 64u;
    uint8_t* mem = wf_opt_ir_arena_alloc(&cols.arena, 32u * p, 64);
    if (!mem) abort();
    *s = (WfOptSoAFunc){
        .base_fn = fn, .inst_count = n, .inst_pad = p, .block_count = fn->block_count,
        .op = mem, .ty = mem+p, .flags = (void*)(mem+2*p),
        .op0 = (void*)(mem+4*p), .op1 = (void*)(mem+8*p), .op2 = (void*)(mem+12*p),
        .imm_u64 = (void*)(mem+16*p), .alias_id = (void*)(mem+24*p), .meta = (void*)(mem+28*p)
    };
    if (map)
        write_columns(s, fn->insts, fn->aux, n, map, nd, sentinel);
    else
        write_columns(s, fn->insts, fn->aux, n, NULL, 0, 0);
    uint32_t t = p - n;
    memset(s->op + n, 0, t);
    memset(s->ty + n, 0, t);
    memset(s->flags + n, 0, t * 2);
    memset(s->op0 + n, 255, t * 4);
    memset(s->op1 + n, 255, t * 4);
    memset(s->op2 + n, 255, t * 4);
    memset(s->imm_u64 + n, 0, t * 8);
    memset(s->alias_id + n, 0, t * 4);
    memset(s->meta + n, 0, t * 4);
    return s;
}
