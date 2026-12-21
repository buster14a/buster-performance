// Pin tool: a value-level trace of one buster-wf-cc compile, reduced on line to the tables an offline
// pattern miner needs. Pin's API is C++; the miner (distill.c) is C.
//
// Per static instruction ("site"): executions, a modelled branch predictor's mispredicts by engine stage,
// the invariance of the value it produces, loads that reread unchanged memory, silent stores.
// Per function: every invocation's inputs (caller-saved registers read before written, memory read before
// written inside the invocation) and outputs (stores outside its own frame, rax) as hashes, so that an
// invocation whose inputs were seen before is a recomputation ("strict repeat"). A looser signature keeps the
// loaded non-pointer values in order and drops addresses and registers ("content repeat"), and a third keeps
// control flow alone ("path repeat"). Repeats are credited to the outermost repeating invocation only.
//
// Output (prefix from -o): PREFIX.sites, PREFIX.fns, PREFIX.summary, PREFIX.l1i (text, tab separated).
#include "pin.H"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef UINT64 u64;
typedef UINT32 u32;
typedef UINT16 u16;
typedef UINT8 u8;

#define NSTAGE 10u
#define STAGE_START 9u
#define MAX_SITE (1u << 20)
#define MAX_FN (1u << 16)
#define MAX_DEPTH 256u

enum
{
    SF_COND = 1u << 0,
    SF_IND = 1u << 1,
    SF_CALL = 1u << 2,
    SF_RET = 1u << 3,
    SF_LOAD = 1u << 4,
    SF_STORE = 1u << 5,
    SF_STACK = 1u << 6,   // memory operand is rsp-based or a push/pop
    SF_SIMD = 1u << 7,    // touches an xmm/ymm/zmm or mask register
    SF_OUT = 1u << 8,     // produces a general register from register or memory sources (output value tracked)
    SF_GATHER = 1u << 9,  // gather or scatter
    SF_DIV = 1u << 10,
    SF_REP = 1u << 11,
    SF_COMPRESS_MEM = 1u << 12, // vpcompress* / vpexpand* with a memory operand
    SF_JMP = 1u << 13,    // direct unconditional jump
    SF_LOADVAL = 1u << 14 // load whose value is tracked as the site's output
};

struct Site
{
    u64 pc;
    u64 target; // direct branch target, else 0
    u32 flags;
    u32 size;
    char* text;
    u64 exec;
    u64 taken;
    u64 misp;
    u32 misp_stage[NSTAGE];
    u64 first_val;
    u64 last_val;
    u64 lvp_hits;  // output equal to the previous output of this site
    u64 out_n;
    u32 varied;
    u64 last_ea;
    u32 last_t;
    u64 redundant; // load: same address as this site's last execution and no store to it since
    u64 silent;    // store: wrote the bytes already there
    u64 mem_n;
};

struct Fn
{
    u64 addr;
    u64 calls;
    u64 incl_ins;
    u64 incl_misp;
    u64 child_ins;
    u64 rep_calls[3]; // strict, content, path
    u64 rep_ins[3];
    u64 rep_misp[3];
    u64 rep_in_words;  // strict repeats: inputs a memo key would have to cover
    u64 rep_out_words; // strict repeats: outputs a memo hit would have to replay
    u64 all_in_words;
    u64 all_out_words;
    u64 out_mismatch;  // strict input repeat whose memory outputs differed (signature misses an input)
    u64 rax_mismatch;
    u64 pure_calls;    // no store outside the invocation's own frame
    u64 cred_ins;      // strict repeats credited to this function as the outermost repeater (disjoint)
    u64 cred_misp;
    u64 cred_calls;
    u64 guard_misp;    // a local-history predictor's misses on this function's strict hit/miss sequence
    u64 guard_flips;
    u64 cguard_misp;   // the same for content hits
    u64 x_calls;       // strict repeats of an invocation of another process (-xload)
    u64 x_ins;
    u64 x_misp;
    u64 first_rax;
    u32 rax_varied;
    u32 is_loop;
    u32 last_hit;
    u32 lhist;
    u32 clhist;
    u8 gctr[256];
    u8 cgctr[256];
};

struct Frame
{
    u64 entry_sp;
    u64 start_ins;
    u64 start_misp;
    u64 in_hash;
    u64 val_hash;
    u64 path_hash;
    u64 out_base;
    u64 out_stack;
    u64 child_ins;
    u64 cred_rel[3]; // content, path, other process: instructions in outermost repeating invocations below this frame
    u64 cred_rel_misp[3];
    u32 start_t;
    u32 fn;
    u32 in_words;
    u32 out_words_base;
    u32 out_stack_words;
    u32 settled;
    u32 is_loop;
    u32 cred_head;
    u32 cred_tail;
};

struct Cred
{
    u64 ins;
    u32 misp;
    u32 fn;
    u32 next;
    u32 calls;
};

static KNOB<std::string> knob_out(KNOB_MODE_WRITEONCE, "pintool", "o", "valtrace", "output prefix");
static KNOB<std::string> knob_pload(KNOB_MODE_WRITEONCE, "pintool", "pload", "", "predictor state to start from");
static KNOB<std::string> knob_xload(KNOB_MODE_WRITEONCE, "pintool", "xload", "", "strict signatures of another process");
static KNOB<std::string> knob_xsave(KNOB_MODE_WRITEONCE, "pintool", "xsave", "", "file for this process's strict signatures");
static KNOB<std::string> knob_psave(KNOB_MODE_WRITEONCE, "pintool", "psave", "", "file for the predictor state at exit");

static inline u64 mix(u64 x)
{
    x ^= x >> 33;
    x *= UINT64_C(0xff51afd7ed558ccd);
    x ^= x >> 33;
    x *= UINT64_C(0xc4ceb9fe1a85ec53);
    x ^= x >> 33;
    return x;
}

// ---------------------------------------------------------------- state
static u64 g_icount;
static u32 g_stage = STAGE_START;
static u64 g_stage_ins[NSTAGE];
static u64 g_stage_misp[NSTAGE];
static u64 g_stage_cond[NSTAGE];
static u64 g_stage_ind[NSTAGE];
static u64 g_stage_ind_misp[NSTAGE];
static u64 g_misp;
static Site* g_site;
static u32 g_site_count = 1u;
static u32* g_site_of; // by pc - g_text_lo
static u32* g_fn_of;
static ADDRINT g_text_lo, g_text_hi, g_img_lo, g_img_hi;
static Fn* g_fn;
static u32 g_fn_count = 1u;
static Frame g_frame[MAX_DEPTH];
static u32 g_depth; // index of the top frame
static u64 g_out_sum;
static u32 g_out_words;
static Cred* g_cred;
static u32 g_cred_count = 1u;
static u32 g_cred_free;
static u64 g_deep_calls;
static u64 g_w_ea;
static u32 g_w_size;
static u64 g_w_old;
static u32 g_live;
static u64 g_stack_base; // the stack pointer at the first call: stack addresses and pointers are hashed relative to it

static inline u64 norm(u64 v)
{
    return (v - (g_stack_base - (UINT64_C(1) << 26)) < (UINT64_C(1) << 27)) ? v - g_stack_base + UINT64_C(0x5000000000000000) : v;
}

// ---------------------------------------------------------------- shadow memory: time of the last store per 8 bytes
#define SH_BUCKETS (1u << 18)
struct ShPage
{
    u64 page;
    u32* t;
};
static ShPage g_sh[SH_BUCKETS];
static u64 g_sh_last_page = ~UINT64_C(0);
static u32* g_sh_last;

static u32* sh_page(u64 page)
{
    u32* result;
    if (page == g_sh_last_page)
    {
        result = g_sh_last;
    }
    else
    {
        u32 b = (u32)(mix(page) & (SH_BUCKETS - 1u));
        while (g_sh[b].t != NULL && g_sh[b].page != page)
        {
            b = (b + 1u) & (SH_BUCKETS - 1u);
        }
        if (g_sh[b].t == NULL)
        {
            g_sh[b].page = page;
            g_sh[b].t = (u32*)calloc(512u, sizeof(u32));
        }
        result = g_sh[b].t;
        g_sh_last_page = page;
        g_sh_last = result;
    }
    return result;
}

static inline u32 sh_get(u64 ea)
{
    return sh_page(ea >> 12)[(ea >> 3) & 511u];
}

static inline void sh_set(u64 ea, u32 size, u32 t)
{
    const u64 last = ea + size - 1u;
    for (u64 a = ea & ~UINT64_C(7); a <= last; a += 8u)
    {
        sh_page(a >> 12)[(a >> 3) & 511u] = t;
    }
}

// ---------------------------------------------------------------- signature sets
struct SigSet
{
    u64* key;
    u64* val;
    u64 mask;
    u64 used;
};
static SigSet g_sig[3];
static SigSet g_xsig;

static void sig_init(SigSet* s, u32 log)
{
    s->mask = (UINT64_C(1) << log) - 1u;
    s->key = (u64*)calloc(s->mask + 1u, sizeof(u64));
    s->val = (u64*)calloc(s->mask + 1u, sizeof(u64));
    s->used = 0u;
}

// true when the key was already there; *slot is the key's value cell.
static bool sig_put(SigSet* s, u64 key, u64** slot)
{
    bool found = false;
    if (key == 0u)
    {
        key = 1u;
    }
    u64 b = mix(key) & s->mask;
    while (s->key[b] != 0u && s->key[b] != key)
    {
        b = (b + 1u) & s->mask;
    }
    if (s->key[b] == key)
    {
        found = true;
    }
    else if (s->used < s->mask - (s->mask >> 3))
    {
        s->key[b] = key;
        s->used += 1u;
    }
    *slot = &s->val[b];
    return found;
}

static bool sig_has(const SigSet* s, u64 key)
{
    bool found = false;
    if (s->key != NULL)
    {
        if (key == 0u)
        {
            key = 1u;
        }
        u64 b = mix(key) & s->mask;
        while (s->key[b] != 0u && s->key[b] != key)
        {
            b = (b + 1u) & s->mask;
        }
        found = s->key[b] == key;
    }
    return found;
}

// ---------------------------------------------------------------- branch predictor: TAGE (12 tagged tables) and a tagged indirect predictor
#define NT 12
#ifndef LOGT
#define LOGT 12
#endif
#define TAGB 11
#define HBUF 4096u
#define LOGB 14
#define NIT 4
#define LOGIT 10
struct TEnt
{
    INT8 ctr;
    u8 u;
    u16 tag;
};
struct ITEnt
{
    u32 target;
    u16 tag;
    u8 ctr;
    u8 u;
};
struct Fold
{
    u32 comp;
    u32 clen;
    u32 olen;
    u32 outpoint;
};
struct Predictor
{
    TEnt tt[NT][1u << LOGT];
    INT8 bim[1u << LOGB];
    ITEnt it[NIT][1u << LOGIT];
    u32 ibase[1u << 12];
    u8 gh[HBUF];
    Fold fi[NT], ft0[NT], ft1[NT], iti[NIT], itt[NIT];
    u32 ghp;
    u32 path;
    INT32 use_alt;
    u32 tick;
    u32 lfsr;
};
static Predictor* g_p;
static const u32 g_hl[NT] = {4u, 6u, 10u, 16u, 25u, 40u, 64u, 101u, 160u, 254u, 403u, 640u};
static const u32 g_ihl[NIT] = {8u, 24u, 64u, 160u};

static void fold_init(Fold* f, u32 olen, u32 clen)
{
    f->comp = 0u;
    f->olen = olen;
    f->clen = clen;
    f->outpoint = olen % clen;
}

static inline void fold_update(Fold* f, const u8* h, u32 pt)
{
    f->comp = (f->comp << 1) | h[pt & (HBUF - 1u)];
    f->comp ^= (u32)h[(pt + f->olen) & (HBUF - 1u)] << f->outpoint;
    f->comp ^= f->comp >> f->clen;
    f->comp &= (1u << f->clen) - 1u;
}

static void pred_init(void)
{
    g_p = (Predictor*)calloc(1u, sizeof(Predictor));
    for (u32 i = 0u; i < NT; i += 1u)
    {
        fold_init(&g_p->fi[i], g_hl[i], LOGT);
        fold_init(&g_p->ft0[i], g_hl[i], TAGB);
        fold_init(&g_p->ft1[i], g_hl[i], TAGB - 1u);
    }
    for (u32 i = 0u; i < NIT; i += 1u)
    {
        fold_init(&g_p->iti[i], g_ihl[i], LOGIT);
        fold_init(&g_p->itt[i], g_ihl[i], 9u);
    }
    for (u32 i = 0u; i < (1u << LOGB); i += 1u)
    {
        g_p->bim[i] = 1; // weakly not taken: an unseen branch falls through
    }
    g_p->lfsr = 0x12345u;
}

static inline void hist_push(u32 bit)
{
    Predictor* p = g_p;
    p->ghp = (p->ghp - 1u) & (HBUF - 1u);
    p->gh[p->ghp] = (u8)(bit & 1u);
    for (u32 i = 0u; i < NT; i += 1u)
    {
        fold_update(&p->fi[i], p->gh, p->ghp);
        fold_update(&p->ft0[i], p->gh, p->ghp);
        fold_update(&p->ft1[i], p->gh, p->ghp);
    }
    for (u32 i = 0u; i < NIT; i += 1u)
    {
        fold_update(&p->iti[i], p->gh, p->ghp);
        fold_update(&p->itt[i], p->gh, p->ghp);
    }
}

// true on a mispredict
static bool pred_cond(u64 pc, bool taken)
{
    Predictor* p = g_p;
    u32 idx[NT];
    u32 tag[NT];
    const u32 pch = (u32)(pc ^ (pc >> 16));
    int hit = -1;
    int alt = -1;
    for (int i = NT - 1; i >= 0; i -= 1)
    {
        idx[i] = (pch ^ (pch >> (LOGT - (u32)i % 4u)) ^ p->fi[i].comp ^ (p->path >> (u32)i % 3u)) & ((1u << LOGT) - 1u);
        tag[i] = (pch ^ p->ft0[i].comp ^ (p->ft1[i].comp << 1)) & ((1u << TAGB) - 1u);
        if (p->tt[i][idx[i]].tag == tag[i] && p->tt[i][idx[i]].u != 0xffu)
        {
            if (hit < 0)
            {
                hit = i;
            }
            else if (alt < 0)
            {
                alt = i;
            }
        }
    }
    const u32 bi = pch & ((1u << LOGB) - 1u);
    const bool bimpred = p->bim[bi] >= 2;
    const bool altpred = alt >= 0 ? p->tt[alt][idx[alt]].ctr >= 0 : bimpred;
    bool pred = bimpred;
    bool provpred = bimpred;
    bool weak = false;
    if (hit >= 0)
    {
        TEnt* e = &p->tt[hit][idx[hit]];
        provpred = e->ctr >= 0;
        weak = (e->ctr == 0 || e->ctr == -1) && e->u == 0u;
        pred = (weak && p->use_alt >= 0) ? altpred : provpred;
    }
    const bool misp = pred != taken;
    // update
    if (hit >= 0)
    {
        TEnt* e = &p->tt[hit][idx[hit]];
        if (weak && provpred != altpred)
        {
            if (altpred == taken)
            {
                p->use_alt += p->use_alt < 7 ? 1 : 0;
            }
            else
            {
                p->use_alt -= p->use_alt > -8 ? 1 : 0;
            }
        }
        if (provpred != altpred)
        {
            if (provpred == taken)
            {
                e->u += e->u < 3u ? 1u : 0u;
            }
            else
            {
                e->u -= e->u > 0u ? 1u : 0u;
            }
        }
        if (taken)
        {
            e->ctr += e->ctr < 3 ? 1 : 0;
        }
        else
        {
            e->ctr -= e->ctr > -4 ? 1 : 0;
        }
        if (alt < 0 && e->u == 0u)
        {
            if (taken)
            {
                p->bim[bi] += p->bim[bi] < 3 ? 1 : 0;
            }
            else
            {
                p->bim[bi] -= p->bim[bi] > 0 ? 1 : 0;
            }
        }
    }
    else
    {
        if (taken)
        {
            p->bim[bi] += p->bim[bi] < 3 ? 1 : 0;
        }
        else
        {
            p->bim[bi] -= p->bim[bi] > 0 ? 1 : 0;
        }
    }
    if (misp && hit < NT - 1)
    {
        p->lfsr = p->lfsr * 1103515245u + 12345u;
        int start = hit + 1 + (int)((p->lfsr >> 16) & 1u);
        if (start > NT - 1)
        {
            start = NT - 1;
        }
        bool done = false;
        for (int j = start; j < NT && !done; j += 1)
        {
            TEnt* e = &p->tt[j][idx[j]];
            if (e->u == 0u)
            {
                e->tag = (u16)tag[j];
                e->ctr = taken ? 0 : -1;
                done = true;
            }
        }
        if (!done)
        {
            for (int j = hit + 1; j < NT; j += 1)
            {
                TEnt* e = &p->tt[j][idx[j]];
                e->u -= e->u > 0u ? 1u : 0u;
            }
        }
    }
    p->tick += 1u;
    if ((p->tick & ((1u << 18) - 1u)) == 0u)
    {
        for (u32 i = 0u; i < NT; i += 1u)
        {
            for (u32 j = 0u; j < (1u << LOGT); j += 1u)
            {
                p->tt[i][j].u >>= 1;
            }
        }
    }
    p->path = (p->path << 1) ^ (u32)(pc >> 2);
    hist_push(taken ? 1u : 0u);
    return misp;
}

static bool pred_indirect(u64 pc, u64 target)
{
    Predictor* p = g_p;
    const u32 pch = (u32)(pc ^ (pc >> 12));
    const u32 t32 = (u32)target;
    int hit = -1;
    u32 idx[NIT];
    u32 tag[NIT];
    for (int i = NIT - 1; i >= 0; i -= 1)
    {
        idx[i] = (pch ^ p->iti[i].comp) & ((1u << LOGIT) - 1u);
        tag[i] = ((pch >> 3) ^ p->itt[i].comp) & 0x1ffu;
        if (hit < 0 && p->it[i][idx[i]].tag == tag[i] && p->it[i][idx[i]].target != 0u)
        {
            hit = i;
        }
    }
    const u32 bi = pch & 0xfffu;
    const u32 pred = hit >= 0 ? p->it[hit][idx[hit]].target : p->ibase[bi];
    const bool misp = pred != t32;
    if (hit >= 0)
    {
        ITEnt* e = &p->it[hit][idx[hit]];
        if (e->target == t32)
        {
            e->ctr += e->ctr < 3u ? 1u : 0u;
        }
        else if (e->ctr > 0u)
        {
            e->ctr -= 1u;
        }
        else
        {
            e->target = t32;
        }
    }
    else
    {
        p->ibase[bi] = t32;
    }
    if (misp && hit < NIT - 1)
    {
        const int j = hit + 1;
        ITEnt* e = &p->it[j][idx[j]];
        e->tag = (u16)tag[j];
        e->target = t32;
        e->ctr = 0u;
    }
    hist_push((u32)(target >> 2) ^ (u32)(target >> 5));
    hist_push((u32)(target >> 3) ^ (u32)(target >> 7));
    return misp;
}

// ---------------------------------------------------------------- cache model
// Zen 5's geometry, least-recently-used replacement, no prefetcher, no op cache: the L1I count is what the decoder would
// fetch if every instruction came from it, the data counts an upper bound that hardware prefetch removes for streams.
struct Cache
{
    u64* tag;
    u32 sets;
    u32 ways;
};
static Cache g_l1i, g_l1d, g_l2;
static u64 g_last_iline = ~UINT64_C(0);
static u64 g_last_dline = ~UINT64_C(0);
static u64 g_stage_l1i[NSTAGE];
static u64 g_stage_l1d[NSTAGE];
static u64 g_stage_l2i[NSTAGE];
static u64 g_stage_l2d[NSTAGE];
static u64 g_stage_iline[NSTAGE]; // code lines entered (a change of 64-byte line)
static u32* g_site_l1i;

static void cache_init(Cache* c, u32 sets, u32 ways)
{
    c->sets = sets;
    c->ways = ways;
    c->tag = (u64*)calloc((size_t)sets * ways, sizeof(u64));
}

// true on a hit; the line becomes the most recently used of its set
static inline bool cache_access(Cache* c, u64 line)
{
    u64* const set = c->tag + (size_t)(line & (c->sets - 1u)) * c->ways;
    const u64 key = line + 1u;
    bool hit = false;
    u32 w = 0u;
    while (w < c->ways && set[w] != key)
    {
        w += 1u;
    }
    if (w < c->ways)
    {
        hit = true;
    }
    else
    {
        w = c->ways - 1u;
    }
    while (w > 0u)
    {
        set[w] = set[w - 1u];
        w -= 1u;
    }
    set[0] = key;
    return hit;
}

static inline void code_line(u32 id, u64 line)
{
    g_stage_iline[g_stage] += 1u;
    if (!cache_access(&g_l1i, line))
    {
        g_stage_l1i[g_stage] += 1u;
        g_site_l1i[id] += 1u;
        if (!cache_access(&g_l2, line))
        {
            g_stage_l2i[g_stage] += 1u;
        }
    }
}

static inline void data_line(u64 line)
{
    if (line != g_last_dline)
    {
        g_last_dline = line;
        if (!cache_access(&g_l1d, line))
        {
            g_stage_l1d[g_stage] += 1u;
            if (!cache_access(&g_l2, line))
            {
                g_stage_l2d[g_stage] += 1u;
            }
        }
    }
}

static inline void data_touch(u64 ea, u32 size)
{
    data_line(ea >> 6);
    if (((ea + size - 1u) >> 6) != (ea >> 6))
    {
        data_line((ea + size - 1u) >> 6);
    }
}

// ---------------------------------------------------------------- analysis routines
static VOID PIN_FAST_ANALYSIS_CALL on_ins(u32 id)
{
    g_icount += 1u;
    g_stage_ins[g_stage] += 1u;
    Site* const s = &g_site[id];
    s->exec += 1u;
    const u64 line = s->pc >> 6;
    const u64 last = (s->pc + s->size - 1u) >> 6;
    if (line != g_last_iline)
    {
        g_last_iline = line;
        code_line(id, line);
    }
    if (last != line)
    {
        g_last_iline = last;
        code_line(id, last);
    }
}

static VOID on_stage(ADDRINT stage)
{
    g_stage = (u32)stage < NSTAGE ? (u32)stage : STAGE_START;
}

static void loop_edge(ADDRINT target, ADDRINT sp);
static VOID PIN_FAST_ANALYSIS_CALL on_cond(u32 id, ADDRINT pc, BOOL taken, ADDRINT sp)
{
    Site* s = &g_site[id];
    s->taken += taken ? 1u : 0u;
    g_stage_cond[g_stage] += 1u;
    if (pred_cond(pc, taken != 0))
    {
        s->misp += 1u;
        s->misp_stage[g_stage] += 1u;
        g_stage_misp[g_stage] += 1u;
        g_misp += 1u;
    }
    for (u32 d = g_depth;; d -= 1u)
    {
        g_frame[d].path_hash = mix(g_frame[d].path_hash ^ ((u64)id << 1) ^ (taken ? 1u : 0u));
        if (d == 0u)
        {
            break;
        }
    }
    if (taken && s->target != 0u && s->target <= pc)
    {
        loop_edge(s->target, sp);
    }
}

static VOID PIN_FAST_ANALYSIS_CALL on_ind(u32 id, ADDRINT pc, ADDRINT target)
{
    Site* s = &g_site[id];
    g_stage_ind[g_stage] += 1u;
    if (pred_indirect(pc, target))
    {
        s->misp += 1u;
        s->misp_stage[g_stage] += 1u;
        g_stage_ind_misp[g_stage] += 1u;
        g_stage_misp[g_stage] += 1u;
        g_misp += 1u;
    }
    for (u32 d = g_depth;; d -= 1u)
    {
        g_frame[d].path_hash = mix(g_frame[d].path_hash ^ target);
        if (d == 0u)
        {
            break;
        }
    }
}

static void loop_edge(ADDRINT target, ADDRINT sp);
static VOID PIN_FAST_ANALYSIS_CALL on_jmp(ADDRINT pc, ADDRINT target, ADDRINT sp)
{
    hist_push((u32)(pc >> 2));
    if (target <= pc && target >= g_text_lo)
    {
        loop_edge(target, sp);
    }
}

static u32 fn_id(ADDRINT addr)
{
    u32 result = 0u;
    if (addr >= g_text_lo && addr < g_text_hi)
    {
        result = g_fn_of[addr - g_text_lo];
        if (result == 0u && g_fn_count < MAX_FN)
        {
            result = g_fn_count;
            g_fn_count += 1u;
            g_fn_of[addr - g_text_lo] = result;
            g_fn[result].addr = addr;
        }
    }
    return result;
}

static u32 cred_new(u32 fn, u64 ins, u32 misp)
{
    u32 c = g_cred_free;
    if (c != 0u)
    {
        g_cred_free = g_cred[c].next;
    }
    else
    {
        c = g_cred_count;
        g_cred_count += 1u;
    }
    g_cred[c].fn = fn;
    g_cred[c].ins = ins;
    g_cred[c].misp = misp;
    g_cred[c].next = 0u;
    g_cred[c].calls = 1u;
    return c;
}

static void frame_push(ADDRINT target, ADDRINT entry_sp, u32 is_loop)
{
    if (g_depth + 1u < MAX_DEPTH)
    {
        g_depth += 1u;
        Frame* f = &g_frame[g_depth];
        memset(f, 0, sizeof(*f));
        f->entry_sp = entry_sp;
        f->start_ins = g_icount;
        f->start_t = (u32)g_icount;
        f->start_misp = g_misp;
        f->fn = fn_id(target);
        f->out_base = g_out_sum;
        f->out_words_base = g_out_words;
        f->is_loop = is_loop;
        g_fn[f->fn].is_loop = is_loop;
    }
    else
    {
        g_deep_calls += 1u;
    }
}

static void frame_pop(ADDRINT rax)
{
    Frame* f = &g_frame[g_depth];
    Frame* parent = &g_frame[g_depth - 1u];
    Fn* fn = &g_fn[f->fn];
    const u64 incl = g_icount - f->start_ins;
    const u32 misp = (u32)(g_misp - f->start_misp);
    const u64 out_hash = (g_out_sum - f->out_base) + f->out_stack;
    const u32 out_words = (g_out_words - f->out_words_base) + f->out_stack_words;
    u64* slot;
    fn->calls += 1u;
    fn->incl_ins += incl;
    fn->incl_misp += misp;
    fn->child_ins += f->child_ins;
    fn->all_in_words += f->in_words;
    fn->all_out_words += out_words;
    parent->child_ins += incl;
    if (out_words == 0u)
    {
        fn->pure_calls += 1u;
    }
    if (fn->calls == 1u)
    {
        fn->first_rax = rax;
    }
    else if (fn->first_rax != rax)
    {
        fn->rax_varied = 1u;
    }
    // strict
    const u64 strict_key = mix(f->in_hash + g_fn[f->fn].addr * UINT64_C(0x9e3779b97f4a7c15));
    const bool strict = sig_put(&g_sig[0], strict_key, &slot);
    if (sig_has(&g_xsig, strict_key))
    {
        fn->x_calls += 1u;
        fn->x_ins += incl;
        fn->x_misp += misp;
        parent->cred_rel[2] += incl;
        parent->cred_rel_misp[2] += misp;
    }
    else
    {
        parent->cred_rel[2] += f->cred_rel[2];
        parent->cred_rel_misp[2] += f->cred_rel_misp[2];
    }
    const u64 outsig = mix(out_hash) ^ (mix(rax) << 1);
    if (strict)
    {
        fn->rep_calls[0] += 1u;
        fn->rep_ins[0] += incl;
        fn->rep_misp[0] += misp;
        fn->rep_in_words += f->in_words;
        fn->rep_out_words += out_words;
        if ((*slot >> 32) != (mix(out_hash) >> 32))
        {
            fn->out_mismatch += 1u;
        }
        else if (*slot != ((mix(out_hash) >> 32 << 32) | (mix(rax) & 0xffffffffu)))
        {
            fn->rax_mismatch += 1u;
        }
    }
    else
    {
        *slot = (mix(out_hash) >> 32 << 32) | (mix(rax) & 0xffffffffu);
    }
    (void)outsig;
    // the guard a memo of this function would add: a local-history predictor on hit/miss
    {
        const u32 h = fn->lhist & 0xffu;
        const bool gpred = fn->gctr[h] >= 2u;
        if (gpred != strict)
        {
            fn->guard_misp += 1u;
        }
        if (strict)
        {
            fn->gctr[h] += fn->gctr[h] < 3u ? 1u : 0u;
        }
        else
        {
            fn->gctr[h] -= fn->gctr[h] > 0u ? 1u : 0u;
        }
        fn->lhist = (fn->lhist << 1) | (strict ? 1u : 0u);
        if (fn->calls > 1u && fn->last_hit != (strict ? 1u : 0u))
        {
            fn->guard_flips += 1u;
        }
        fn->last_hit = strict ? 1u : 0u;
    }
    // disjoint credit: the outermost strict repeat takes its whole subtree
    if (strict)
    {
        u32 c = f->cred_head;
        while (c != 0u)
        {
            const u32 next = g_cred[c].next;
            g_cred[c].next = g_cred_free;
            g_cred_free = c;
            c = next;
        }
        f->cred_head = cred_new(f->fn, incl, misp);
        f->cred_tail = f->cred_head;
    }
    if (f->cred_head != 0u)
    {
        if (parent->cred_tail != 0u)
        {
            g_cred[parent->cred_tail].next = f->cred_head;
        }
        else
        {
            parent->cred_head = f->cred_head;
        }
        parent->cred_tail = f->cred_tail;
    }
    // content and path
    const u64 keys[2] = {mix(f->val_hash + f->fn * UINT64_C(0x9e3779b97f4a7c15)), mix(f->path_hash + f->fn * UINT64_C(0x9e3779b97f4a7c15))};
    for (u32 k = 0u; k < 2u; k += 1u)
    {
        const bool hit = sig_put(&g_sig[k + 1u], keys[k], &slot);
        if (k == 0u)
        {
            const u32 h = fn->clhist & 0xffu;
            if ((fn->cgctr[h] >= 2u) != hit)
            {
                fn->cguard_misp += 1u;
            }
            if (hit)
            {
                fn->cgctr[h] += fn->cgctr[h] < 3u ? 1u : 0u;
            }
            else
            {
                fn->cgctr[h] -= fn->cgctr[h] > 0u ? 1u : 0u;
            }
            fn->clhist = (fn->clhist << 1) | (hit ? 1u : 0u);
        }
        if (hit)
        {
            fn->rep_calls[k + 1u] += 1u;
            fn->rep_ins[k + 1u] += incl;
            fn->rep_misp[k + 1u] += misp;
            parent->cred_rel[k] += incl;
            parent->cred_rel_misp[k] += misp;
        }
        else
        {
            parent->cred_rel[k] += f->cred_rel[k];
            parent->cred_rel_misp[k] += f->cred_rel_misp[k];
        }
    }
    // after a call the caller's caller-saved registers hold the callee's values; what an iteration wrote, its parent wrote
    parent->settled |= f->is_loop ? f->settled : 0x1ffu;
    g_depth -= 1u;
}

static VOID PIN_FAST_ANALYSIS_CALL on_call(ADDRINT target, ADDRINT sp)
{
    hist_push((u32)(target >> 2));
    if (g_stack_base == 0u)
    {
        g_stack_base = sp;
    }
    frame_push(target, sp - 8u, 0u);
}

// a taken backward branch to `target` ends one iteration of the loop headed there and starts the next
static void loop_edge(ADDRINT target, ADDRINT sp)
{
    u32 found = 0u;
    for (u32 d = g_depth; d > 0u && g_frame[d].is_loop && found == 0u; d -= 1u)
    {
        if (g_fn[g_frame[d].fn].addr == target)
        {
            found = d;
        }
    }
    if (found != 0u)
    {
        while (g_depth >= found)
        {
            frame_pop(0u);
        }
    }
    frame_push(target, sp - 4u, 1u);
}

static VOID PIN_FAST_ANALYSIS_CALL on_ret(ADDRINT sp, ADDRINT rax)
{
    hist_push((u32)(sp >> 3));
    if (g_deep_calls != 0u && g_depth + 1u >= MAX_DEPTH && g_frame[g_depth].entry_sp != sp)
    {
        g_deep_calls -= 1u;
    }
    else
    {
        while (g_depth > 0u && g_frame[g_depth].entry_sp < sp)
        {
            frame_pop(0u);
        }
        if (g_depth > 0u && g_frame[g_depth].entry_sp == sp)
        {
            frame_pop(rax);
        }
    }
}

static inline bool is_pointer(u64 v)
{
    return (v >= g_img_lo && v < g_img_hi) || (v >= UINT64_C(0x00007e0000000000) && v < UINT64_C(0x0000800000000000));
}

static VOID PIN_FAST_ANALYSIS_CALL on_load(u32 id, ADDRINT ea, u32 size, ADDRINT sp)
{
    data_touch(ea, size);
    Site* s = &g_site[id];
    u64 v = 0u;
    if (size == 8u)
    {
        v = *(const u64*)ea;
    }
    else if (size == 4u)
    {
        v = *(const u32*)ea;
    }
    else if (size == 1u)
    {
        v = *(const u8*)ea;
    }
    else if (size == 2u)
    {
        v = *(const u16*)ea;
    }
    else
    {
        u8 buf[64];
        const u32 n = size <= 64u ? size : 64u;
        memset(buf, 0, sizeof(buf));
        PIN_SafeCopy(buf, (const VOID*)ea, n);
        for (u32 i = 0u; i < n; i += 8u)
        {
            u64 w;
            memcpy(&w, buf + i, 8u);
            v = mix(v ^ w);
        }
    }
    const u32 lw = sh_get(ea);
    s->mem_n += 1u;
    if (s->last_ea == ea && s->mem_n > 1u && lw < s->last_t)
    {
        s->redundant += 1u;
    }
    s->last_ea = ea;
    s->last_t = (u32)g_icount;
    if ((s->flags & SF_LOADVAL) != 0u)
    {
        if (s->out_n == 0u)
        {
            s->first_val = v;
        }
        else
        {
            s->varied |= v != s->first_val ? 1u : 0u;
            s->lvp_hits += v == s->last_val ? 1u : 0u;
        }
        s->last_val = v;
        s->out_n += 1u;
    }
    // live-in of every frame that started after the bytes were last written
    const u64 h = mix(norm(ea) * UINT64_C(0x9e3779b97f4a7c15) ^ (size == 8u ? norm(v) : v) ^ ((u64)size << 56));
    const u64 pv = is_pointer(v) ? UINT64_C(0x7074720000000000) | size : v ^ ((u64)size << 56);
    (void)sp;
    for (u32 d = g_depth; d > 0u && g_frame[d].start_t > lw; d -= 1u)
    {
        Frame* f = &g_frame[d];
        f->in_hash += h;
        f->in_words += 1u;
        f->val_hash = mix(f->val_hash ^ pv);
    }
}

static VOID PIN_FAST_ANALYSIS_CALL on_store_before(ADDRINT ea, u32 size)
{
    data_touch(ea, size);
    g_w_ea = ea;
    g_w_size = size;
    g_w_old = 0u;
    if (size == 8u)
    {
        g_w_old = *(const u64*)ea;
    }
    else if (size == 4u)
    {
        g_w_old = *(const u32*)ea;
    }
    else if (size == 1u)
    {
        g_w_old = *(const u8*)ea;
    }
    else if (size == 2u)
    {
        g_w_old = *(const u16*)ea;
    }
}

static VOID PIN_FAST_ANALYSIS_CALL on_store_after(u32 id, ADDRINT sp)
{
    Site* s = &g_site[id];
    const u64 ea = g_w_ea;
    const u32 size = g_w_size;
    u64 v = 0u;
    bool small = true;
    if (size == 8u)
    {
        v = *(const u64*)ea;
    }
    else if (size == 4u)
    {
        v = *(const u32*)ea;
    }
    else if (size == 1u)
    {
        v = *(const u8*)ea;
    }
    else if (size == 2u)
    {
        v = *(const u16*)ea;
    }
    else
    {
        u8 buf[64];
        const u32 n = size <= 64u ? size : 64u;
        small = false;
        memset(buf, 0, sizeof(buf));
        PIN_SafeCopy(buf, (const VOID*)ea, n);
        for (u32 i = 0u; i < n; i += 8u)
        {
            u64 w;
            memcpy(&w, buf + i, 8u);
            v = mix(v ^ w);
        }
    }
    s->mem_n += 1u;
    if (small && v == g_w_old && sh_get(ea) != 0u)
    {
        s->silent += 1u;
    }
    sh_set(ea, size, (u32)g_icount);
    const u64 h = mix(norm(ea) * UINT64_C(0x9e3779b97f4a7c15) ^ (size == 8u ? norm(v) : v) ^ ((u64)size << 56));
    if (ea >= sp - 128u && ea < g_frame[0].entry_sp)
    {
        // a stack store is an output of the frames whose own frame lies below it
        for (u32 d = g_depth; d > 0u && g_frame[d].entry_sp <= ea; d -= 1u)
        {
            g_frame[d].out_stack += h;
            g_frame[d].out_stack_words += 1u;
        }
    }
    else
    {
        g_out_sum += h;
        g_out_words += 1u;
    }
}

// a push or a store through rsp: its own frame's, never an output; only the shadow needs it
static VOID PIN_FAST_ANALYSIS_CALL on_stack_store(ADDRINT ea, u32 size)
{
    data_touch(ea, size);
    sh_set(ea, size, (u32)g_icount);
}

static ADDRINT PIN_FAST_ANALYSIS_CALL reg_if(u32 rmask, u32 wmask)
{
    Frame* f = &g_frame[g_depth];
    g_live = rmask & ~f->settled;
    f->settled |= rmask | wmask;
    return g_live;
}

static VOID reg_then(ADDRINT rax, ADDRINT rcx, ADDRINT rdx, ADDRINT rsi, ADDRINT rdi, ADDRINT r8, ADDRINT r9, ADDRINT r10, ADDRINT r11, ADDRINT rbx, ADDRINT rbp,
                     ADDRINT r12, ADDRINT r13, ADDRINT r14, ADDRINT r15)
{
    const u64 v[15] = {rax, rcx, rdx, rsi, rdi, r8, r9, r10, r11, rbx, rbp, r12, r13, r14, r15};
    for (u32 r = 0u; r < 15u; r += 1u)
    {
        if ((g_live >> r) & 1u)
        {
            const u64 h = mix(norm(v[r]) + (r + 1u) * UINT64_C(0xd6e8feb86659fd93));
            // an input of the top frame, and of each enclosing frame that passed the register through untouched
            u32 d = g_depth;
            bool more = true;
            while (more)
            {
                Frame* f = &g_frame[d];
                f->in_hash += h;
                f->in_words += 1u;
                more = d > 1u && ((g_frame[d - 1u].settled >> r) & 1u) == 0u;
                if (more)
                {
                    d -= 1u;
                    g_frame[d].settled |= 1u << r;
                }
            }
        }
    }
}

static VOID PIN_FAST_ANALYSIS_CALL on_out(u32 id, ADDRINT v)
{
    Site* s = &g_site[id];
    if (s->out_n == 0u)
    {
        s->first_val = v;
    }
    else
    {
        s->varied |= v != s->first_val ? 1u : 0u;
        s->lvp_hits += v == s->last_val ? 1u : 0u;
    }
    s->last_val = v;
    s->out_n += 1u;
}

// ---------------------------------------------------------------- instrumentation
static u32 tracked_reg(REG reg)
{
    u32 result = 0u;
    if (REG_valid(reg) && REG_is_gr(REG_FullRegName(reg)))
    {
        switch (REG_FullRegName(reg))
        {
            case REG_RAX: result = 1u << 0; break;
            case REG_RCX: result = 1u << 1; break;
            case REG_RDX: result = 1u << 2; break;
            case REG_RSI: result = 1u << 3; break;
            case REG_RDI: result = 1u << 4; break;
            case REG_R8: result = 1u << 5; break;
            case REG_R9: result = 1u << 6; break;
            case REG_R10: result = 1u << 7; break;
            case REG_R11: result = 1u << 8; break;
            case REG_RBX: result = 1u << 9; break;
            case REG_RBP: result = 1u << 10; break;
            case REG_R12: result = 1u << 11; break;
            case REG_R13: result = 1u << 12; break;
            case REG_R14: result = 1u << 13; break;
            case REG_R15: result = 1u << 14; break;
            default: break;
        }
    }
    return result;
}

static VOID on_instruction(INS ins, VOID* unused)
{
    (void)unused;
    const ADDRINT pc = INS_Address(ins);
    u32 id = 0u;
    if (pc >= g_text_lo && pc < g_text_hi)
    {
        id = g_site_of[pc - g_text_lo];
        if (id == 0u && g_site_count < MAX_SITE)
        {
            id = g_site_count;
            g_site_count += 1u;
            g_site_of[pc - g_text_lo] = id;
        }
    }
    Site* s = &g_site[id];
    u32 flags = 0u;
    u32 rmask = 0u;
    u32 wmask = 0u;
    bool simd = false;
    bool reg_src = false;
    REG out_reg = REG_INVALID();
    for (u32 i = 0u; i < INS_MaxNumRRegs(ins); i += 1u)
    {
        const REG r = INS_RegR(ins, i);
        rmask |= tracked_reg(r);
        simd |= REG_is_xmm(r) || REG_is_ymm(r) || REG_is_zmm(r) || REG_is_k_mask(r);
        reg_src |= REG_is_gr(REG_FullRegName(r)) && REG_FullRegName(r) != REG_RSP;
    }
    for (u32 i = 0u; i < INS_MaxNumWRegs(ins); i += 1u)
    {
        const REG r = INS_RegW(ins, i);
        wmask |= tracked_reg(r);
        simd |= REG_is_xmm(r) || REG_is_ymm(r) || REG_is_zmm(r) || REG_is_k_mask(r);
        if (!REG_valid(out_reg) && REG_is_gr(REG_FullRegName(r)) && REG_FullRegName(r) != REG_RSP)
        {
            out_reg = REG_FullRegName(r);
        }
    }
    const xed_iclass_enum_t iclass = (xed_iclass_enum_t)INS_Opcode(ins);
    const xed_category_enum_t cat = (xed_category_enum_t)INS_Category(ins);
    const bool is_call = INS_IsCall(ins);
    const bool is_ret = INS_IsRet(ins);
    const bool is_push = iclass == XED_ICLASS_PUSH;
    const bool is_pop = iclass == XED_ICLASS_POP;
    const bool is_xor_self = (iclass == XED_ICLASS_XOR || iclass == XED_ICLASS_SUB) && INS_OperandCount(ins) >= 2u && INS_OperandIsReg(ins, 0u) && INS_OperandIsReg(ins, 1u) &&
                             INS_OperandReg(ins, 0u) == INS_OperandReg(ins, 1u);
    // a zeroing idiom and a callee-saved push read no input
    if (is_xor_self || is_push)
    {
        rmask = is_push ? 0u : rmask & ~wmask;
    }
    if (is_call || is_ret)
    {
        rmask = 0u;
        wmask = 0u;
    }
    flags |= simd ? SF_SIMD : 0u;
    flags |= cat == XED_CATEGORY_COND_BR ? SF_COND : 0u;
    flags |= is_call ? SF_CALL : 0u;
    flags |= is_ret ? SF_RET : 0u;
    flags |= (cat == XED_CATEGORY_GATHER || cat == XED_CATEGORY_SCATTER) ? SF_GATHER : 0u;
    flags |= (iclass == XED_ICLASS_DIV || iclass == XED_ICLASS_IDIV) ? SF_DIV : 0u;
    flags |= INS_HasRealRep(ins) ? SF_REP : 0u;
    flags |= INS_IsMemoryRead(ins) ? SF_LOAD : 0u;
    flags |= INS_IsMemoryWrite(ins) ? SF_STORE : 0u;
    flags |= (INS_IsStackRead(ins) || INS_IsStackWrite(ins) || is_push || is_pop) ? SF_STACK : 0u;
    flags |= (INS_IsIndirectControlFlow(ins) && !is_ret) ? SF_IND : 0u;
    flags |= (INS_IsDirectControlFlow(ins) && !is_call && cat != XED_CATEGORY_COND_BR) ? SF_JMP : 0u;
    {
        const std::string text = INS_Disassemble(ins);
        if ((text.find("vpcompress") != std::string::npos || text.find("vpexpand") != std::string::npos) && (INS_IsMemoryRead(ins) || INS_IsMemoryWrite(ins)))
        {
            flags |= SF_COMPRESS_MEM;
        }
        if (s->text == NULL)
        {
            s->text = strdup(text.c_str());
        }
    }
    const bool std_mem = INS_IsStandardMemop(ins) && INS_MemoryOperandCount(ins) > 0u;
    const bool plain_load = std_mem && INS_IsMemoryRead(ins) && !is_ret && !INS_HasRealRep(ins);
    const bool after_ok = INS_IsValidForIpointAfter(ins);
    if (REG_valid(out_reg) && after_ok && !is_xor_self && !is_pop && !is_call && (reg_src || INS_IsMemoryRead(ins)) && !INS_IsMemoryWrite(ins))
    {
        if (INS_IsMemoryRead(ins) && iclass == XED_ICLASS_MOV)
        {
            flags |= SF_LOADVAL; // a plain load: the loaded value is the output
        }
        else
        {
            flags |= SF_OUT;
        }
    }
    s->pc = pc;
    s->size = (u32)INS_Size(ins);
    s->flags = flags;
    s->target = INS_IsDirectControlFlow(ins) ? INS_DirectControlFlowTargetAddress(ins) : 0u;

    INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)on_ins, IARG_FAST_ANALYSIS_CALL, IARG_UINT32, id, IARG_END);
    if ((rmask | wmask) != 0u)
    {
        INS_InsertIfCall(ins, IPOINT_BEFORE, (AFUNPTR)reg_if, IARG_FAST_ANALYSIS_CALL, IARG_UINT32, rmask, IARG_UINT32, wmask, IARG_END);
        INS_InsertThenCall(ins, IPOINT_BEFORE, (AFUNPTR)reg_then, IARG_REG_VALUE, REG_RAX, IARG_REG_VALUE, REG_RCX, IARG_REG_VALUE, REG_RDX, IARG_REG_VALUE, REG_RSI,
                           IARG_REG_VALUE, REG_RDI, IARG_REG_VALUE, REG_R8, IARG_REG_VALUE, REG_R9, IARG_REG_VALUE, REG_R10, IARG_REG_VALUE, REG_R11, IARG_REG_VALUE, REG_RBX,
                           IARG_REG_VALUE, REG_RBP, IARG_REG_VALUE, REG_R12, IARG_REG_VALUE, REG_R13, IARG_REG_VALUE, REG_R14, IARG_REG_VALUE, REG_R15, IARG_END);
    }
    if (plain_load)
    {
        INS_InsertPredicatedCall(ins, IPOINT_BEFORE, (AFUNPTR)on_load, IARG_FAST_ANALYSIS_CALL, IARG_UINT32, id, IARG_MEMORYREAD_EA, IARG_MEMORYREAD_SIZE, IARG_REG_VALUE,
                                 REG_STACK_PTR, IARG_END);
    }
    if (std_mem && INS_IsMemoryWrite(ins) && !is_call && !INS_HasRealRep(ins))
    {
        if (is_push || !after_ok)
        {
            INS_InsertPredicatedCall(ins, IPOINT_BEFORE, (AFUNPTR)on_stack_store, IARG_FAST_ANALYSIS_CALL, IARG_MEMORYWRITE_EA, IARG_MEMORYWRITE_SIZE, IARG_END);
        }
        else
        {
            INS_InsertPredicatedCall(ins, IPOINT_BEFORE, (AFUNPTR)on_store_before, IARG_FAST_ANALYSIS_CALL, IARG_MEMORYWRITE_EA, IARG_MEMORYWRITE_SIZE, IARG_END);
            INS_InsertPredicatedCall(ins, IPOINT_AFTER, (AFUNPTR)on_store_after, IARG_FAST_ANALYSIS_CALL, IARG_UINT32, id, IARG_REG_VALUE, REG_STACK_PTR, IARG_END);
        }
    }
    if ((flags & SF_OUT) != 0u)
    {
        INS_InsertPredicatedCall(ins, IPOINT_AFTER, (AFUNPTR)on_out, IARG_FAST_ANALYSIS_CALL, IARG_UINT32, id, IARG_REG_VALUE, out_reg, IARG_END);
    }
    if (cat == XED_CATEGORY_COND_BR)
    {
        INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)on_cond, IARG_FAST_ANALYSIS_CALL, IARG_UINT32, id, IARG_INST_PTR, IARG_BRANCH_TAKEN, IARG_REG_VALUE, REG_STACK_PTR, IARG_END);
    }
    else if (is_call)
    {
        if (INS_IsIndirectControlFlow(ins))
        {
            INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)on_ind, IARG_FAST_ANALYSIS_CALL, IARG_UINT32, id, IARG_INST_PTR, IARG_BRANCH_TARGET_ADDR, IARG_END);
        }
        INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)on_call, IARG_FAST_ANALYSIS_CALL, IARG_BRANCH_TARGET_ADDR, IARG_REG_VALUE, REG_STACK_PTR, IARG_END);
    }
    else if (is_ret)
    {
        INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)on_ret, IARG_FAST_ANALYSIS_CALL, IARG_REG_VALUE, REG_STACK_PTR, IARG_REG_VALUE, REG_RAX, IARG_END);
    }
    else if (INS_IsIndirectControlFlow(ins))
    {
        INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)on_ind, IARG_FAST_ANALYSIS_CALL, IARG_UINT32, id, IARG_INST_PTR, IARG_BRANCH_TARGET_ADDR, IARG_END);
    }
    else if (INS_IsDirectControlFlow(ins))
    {
        INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)on_jmp, IARG_FAST_ANALYSIS_CALL, IARG_INST_PTR, IARG_BRANCH_TARGET_ADDR, IARG_REG_VALUE, REG_STACK_PTR, IARG_END);
    }
}

static VOID on_image(IMG img, VOID* unused)
{
    (void)unused;
    if (IMG_IsMainExecutable(img))
    {
        g_img_lo = IMG_LowAddress(img);
        g_img_hi = IMG_HighAddress(img) + 1u;
        for (SEC sec = IMG_SecHead(img); SEC_Valid(sec); sec = SEC_Next(sec))
        {
            if (SEC_IsExecutable(sec))
            {
                const ADDRINT lo = SEC_Address(sec);
                const ADDRINT hi = lo + SEC_Size(sec);
                g_text_lo = g_text_lo == 0u || lo < g_text_lo ? lo : g_text_lo;
                g_text_hi = hi > g_text_hi ? hi : g_text_hi;
            }
        }
        g_site_of = (u32*)calloc(g_text_hi - g_text_lo + 16u, sizeof(u32));
        g_fn_of = (u32*)calloc(g_text_hi - g_text_lo + 16u, sizeof(u32));
        const RTN rtn = RTN_FindByName(img, "wf_perf_switch_cold");
        if (RTN_Valid(rtn))
        {
            RTN_Open(rtn);
            RTN_InsertCall(rtn, IPOINT_BEFORE, (AFUNPTR)on_stage, IARG_REG_VALUE, REG_RDI, IARG_END);
            RTN_Close(rtn);
        }
    }
}

static VOID on_fini(INT32 code, VOID* unused)
{
    (void)code;
    (void)unused;
    char path[1024];
    while (g_depth > 0u)
    {
        frame_pop(0u);
    }
    // disjoint strict credits reached the root
    for (u32 c = g_frame[0].cred_head; c != 0u; c = g_cred[c].next)
    {
        g_fn[g_cred[c].fn].cred_ins += g_cred[c].ins;
        g_fn[g_cred[c].fn].cred_misp += g_cred[c].misp;
        g_fn[g_cred[c].fn].cred_calls += 1u;
    }
    snprintf(path, sizeof(path), "%s.sites", knob_out.Value().c_str());
    FILE* out = fopen(path, "w");
    fprintf(out, "pc\tfn\tsize\tflags\ttarget\texec\ttaken\tmisp\tmisp_by_stage\tout_n\tvaried\tlvp_hits\tmem_n\tredundant\tsilent\ttext\n");
    for (u32 i = 1u; i < g_site_count; i += 1u)
    {
        const Site* s = &g_site[i];
        if (s->pc != 0u)
        {
            fprintf(out, "%lx\t%s\t%u\t%x\t%lx\t%lu\t%lu\t%lu\t", (unsigned long)s->pc, "-", s->size, s->flags, (unsigned long)s->target,
                    (unsigned long)s->exec, (unsigned long)s->taken, (unsigned long)s->misp);
            for (u32 k = 0u; k < NSTAGE; k += 1u)
            {
                fprintf(out, "%s%u", k ? "," : "", s->misp_stage[k]);
            }
            fprintf(out, "\t%lu\t%u\t%lu\t%lu\t%lu\t%lu\t%s\n", (unsigned long)s->out_n, s->varied, (unsigned long)s->lvp_hits, (unsigned long)s->mem_n,
                    (unsigned long)s->redundant, (unsigned long)s->silent, s->text ? s->text : "");
        }
    }
    fclose(out);
    snprintf(path, sizeof(path), "%s.fns", knob_out.Value().c_str());
    out = fopen(path, "w");
    fprintf(out, "addr\tis_loop\tcalls\tincl_ins\tself_ins\tincl_misp\tstrict_calls\tstrict_ins\tstrict_misp\tcontent_calls\tcontent_ins\tcontent_misp\tpath_calls\tpath_ins\tpath_misp\t"
                 "rep_in_words\trep_out_words\tall_in_words\tall_out_words\tout_mismatch\trax_mismatch\tpure_calls\trax_varied\tcred_calls\tcred_ins\tcred_misp\tguard_misp\tguard_flips\tcguard_misp\tx_calls\tx_ins\tx_misp\n");
    for (u32 i = 0u; i < g_fn_count; i += 1u)
    {
        const Fn* f = &g_fn[i];
        if (f->calls != 0u)
        {
            fprintf(out, "%lx\t%u\t%lu\t%lu\t%lu\t%lu", (unsigned long)f->addr, f->is_loop, (unsigned long)f->calls, (unsigned long)f->incl_ins,
                    (unsigned long)(f->incl_ins - f->child_ins), (unsigned long)f->incl_misp);
            for (u32 k = 0u; k < 3u; k += 1u)
            {
                fprintf(out, "\t%lu\t%lu\t%lu", (unsigned long)f->rep_calls[k], (unsigned long)f->rep_ins[k], (unsigned long)f->rep_misp[k]);
            }
            fprintf(out, "\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%u\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\n", (unsigned long)f->rep_in_words, (unsigned long)f->rep_out_words,
                    (unsigned long)f->all_in_words, (unsigned long)f->all_out_words, (unsigned long)f->out_mismatch, (unsigned long)f->rax_mismatch, (unsigned long)f->pure_calls,
                    f->rax_varied, (unsigned long)f->cred_calls, (unsigned long)f->cred_ins, (unsigned long)f->cred_misp, (unsigned long)f->guard_misp,
                    (unsigned long)f->guard_flips, (unsigned long)f->cguard_misp, (unsigned long)f->x_calls, (unsigned long)f->x_ins, (unsigned long)f->x_misp);
        }
    }
    fclose(out);
    snprintf(path, sizeof(path), "%s.summary", knob_out.Value().c_str());
    out = fopen(path, "w");
    fprintf(out, "instructions\t%lu\nmispredicts_model\t%lu\nsites\t%u\nfunctions\t%u\n", (unsigned long)g_icount, (unsigned long)g_misp, g_site_count - 1u, g_fn_count - 1u);
    fprintf(out, "content_repeat_outermost_ins\t%lu\ncontent_repeat_outermost_misp\t%lu\npath_repeat_outermost_ins\t%lu\npath_repeat_outermost_misp\t%lu\n",
            (unsigned long)g_frame[0].cred_rel[0], (unsigned long)g_frame[0].cred_rel_misp[0], (unsigned long)g_frame[0].cred_rel[1], (unsigned long)g_frame[0].cred_rel_misp[1]);
    fprintf(out, "other_process_repeat_outermost_ins\t%lu\nother_process_repeat_outermost_misp\t%lu\n", (unsigned long)g_frame[0].cred_rel[2],
            (unsigned long)g_frame[0].cred_rel_misp[2]);
    fprintf(out, "signatures\t%lu\t%lu\t%lu\n", (unsigned long)g_sig[0].used, (unsigned long)g_sig[1].used, (unsigned long)g_sig[2].used);
    fprintf(out, "stage\tinstructions\tcond\tind\tmisp\tind_misp\n");
    for (u32 k = 0u; k < NSTAGE; k += 1u)
    {
        fprintf(out, "%u\t%lu\t%lu\t%lu\t%lu\t%lu\n", k, (unsigned long)g_stage_ins[k], (unsigned long)g_stage_cond[k], (unsigned long)g_stage_ind[k],
                (unsigned long)g_stage_misp[k], (unsigned long)g_stage_ind_misp[k]);
    }
    fprintf(out, "stage\tcode_lines_entered\tl1i_miss\tl2_code_miss\tl1d_miss\tl2_data_miss\n");
    for (u32 k = 0u; k < NSTAGE; k += 1u)
    {
        fprintf(out, "c%u\t%lu\t%lu\t%lu\t%lu\t%lu\n", k, (unsigned long)g_stage_iline[k], (unsigned long)g_stage_l1i[k], (unsigned long)g_stage_l2i[k],
                (unsigned long)g_stage_l1d[k], (unsigned long)g_stage_l2d[k]);
    }
    fclose(out);
    snprintf(path, sizeof(path), "%s.l1i", knob_out.Value().c_str());
    out = fopen(path, "w");
    fprintf(out, "pc\tl1i_miss\n");
    for (u32 i = 1u; i < g_site_count; i += 1u)
    {
        if (g_site_l1i[i] != 0u)
        {
            fprintf(out, "%lx\t%u\n", (unsigned long)g_site[i].pc, g_site_l1i[i]);
        }
    }
    fclose(out);
    if (!knob_xsave.Value().empty())
    {
        out = fopen(knob_xsave.Value().c_str(), "wb");
        for (u64 b = 0u; b <= g_sig[0].mask; b += 1u)
        {
            if (g_sig[0].key[b] != 0u)
            {
                fwrite(&g_sig[0].key[b], 8u, 1u, out);
            }
        }
        fclose(out);
    }
    if (!knob_psave.Value().empty())
    {
        out = fopen(knob_psave.Value().c_str(), "wb");
        fwrite(g_p, sizeof(*g_p), 1u, out);
        fclose(out);
    }
}

int main(int argc, char** argv)
{
    PIN_InitSymbols();
    if (PIN_Init(argc, argv))
    {
        fprintf(stderr, "valtrace: bad arguments\n");
        return 2;
    }
    g_site = (Site*)calloc(MAX_SITE, sizeof(Site));
    g_site_l1i = (u32*)calloc(MAX_SITE, sizeof(u32));
    cache_init(&g_l1i, 64u, 8u);     // 32 KiB, 8 ways
    cache_init(&g_l1d, 64u, 12u);    // 48 KiB, 12 ways
    cache_init(&g_l2, 1024u, 16u);   // 1 MiB, 16 ways, code and data
    g_fn = (Fn*)calloc(MAX_FN, sizeof(Fn));
    g_cred = (Cred*)calloc(1u << 24, sizeof(Cred));
    sig_init(&g_sig[0], 24u);
    sig_init(&g_sig[1], 24u);
    sig_init(&g_sig[2], 24u);
    pred_init();
    if (!knob_pload.Value().empty())
    {
        FILE* in = fopen(knob_pload.Value().c_str(), "rb");
        if (in != NULL)
        {
            Predictor* loaded = (Predictor*)calloc(1u, sizeof(Predictor));
            if (fread(loaded, sizeof(*loaded), 1u, in) == 1u)
            {
                memcpy(g_p, loaded, sizeof(*g_p)); // an empty file means a cold predictor
            }
            free(loaded);
            fclose(in);
        }
    }
    if (!knob_xload.Value().empty())
    {
        FILE* in = fopen(knob_xload.Value().c_str(), "rb");
        u64 key;
        u64* slot;
        sig_init(&g_xsig, 24u);
        while (in != NULL && fread(&key, 8u, 1u, in) == 1u)
        {
            sig_put(&g_xsig, key, &slot);
        }
        if (in != NULL)
        {
            fclose(in);
        }
    }
    g_frame[0].entry_sp = ~UINT64_C(0);
    IMG_AddInstrumentFunction(on_image, NULL);
    INS_AddInstrumentFunction(on_instruction, NULL);
    PIN_AddFiniFunction(on_fini, NULL);
    PIN_StartProgram();
    return 0;
}
