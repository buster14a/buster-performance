// Census: how often has a statement's shape been lowered before in the same compilation, under keys of rising strictness,
// and does an equal key give the same operations?
#define MZ_BITS 20u
typedef struct MzSet
{
    uint64_t key[1u << MZ_BITS];
    uint64_t ops[1u << MZ_BITS];
} MzSet;
enum { MZ_K = 6 };
static MzSet* mz_set[MZ_K];
static uint64_t mz_units;
static uint64_t mz_toks;
static uint64_t mz_mops;
static uint64_t mz_hit[MZ_K];
static uint64_t mz_hit_toks[MZ_K];
static uint64_t mz_hit_mops[MZ_K];
static uint64_t mz_same[MZ_K];
static uint64_t mz_same_toks[MZ_K];
static uint64_t mz_len[8];
static uint64_t mz_streak_break[MZ_K];
static uint8_t mz_last[MZ_K];
static const char* const mz_names[MZ_K] = {
    "kinds", "kinds+leaf form", "kinds+leaf form,type", "+member type", "+small constants", "+member names"};

static uint64_t mz_mix(uint64_t h, uint64_t v)
{
    h = (h ^ v) * 0xD6E8FEB86659FD93u;
    return h ^ (h >> 32);
}

static void memo_report(void)
{
    fprintf(stderr, "memo: %llu units %llu tokens %llu mops; by tokens 1-4:%llu 5-8:%llu 9-16:%llu 17-32:%llu 33-64:%llu 65+:%llu\n", (unsigned long long)mz_units, (unsigned long long)mz_toks,
            (unsigned long long)mz_mops, (unsigned long long)mz_len[0], (unsigned long long)mz_len[1], (unsigned long long)mz_len[2], (unsigned long long)mz_len[3], (unsigned long long)mz_len[4], (unsigned long long)mz_len[5]);
    for (uint32_t k = 0u; k < MZ_K; k += 1u)
    {
        fprintf(stderr, "  %-22s seen before: units %5.1f%% tokens %5.1f%% mops %5.1f%%; same operations: units %5.1f%% tokens %5.1f%%; hit/miss changes per unit %.3f\n", mz_names[k],
                100.0 * (double)mz_hit[k] / (double)mz_units, 100.0 * (double)mz_hit_toks[k] / (double)mz_toks, 100.0 * (double)mz_hit_mops[k] / (double)mz_mops,
                100.0 * (double)mz_same[k] / (double)mz_units, 100.0 * (double)mz_same_toks[k] / (double)mz_toks, (double)mz_streak_break[k] / (double)mz_units);
    }
}

static uint32_t mz_find(MzSet* s, uint64_t key)
{
    uint32_t i = (uint32_t)(key >> 40) & ((1u << MZ_BITS) - 1u);
    while (s->key[i] != 0u && s->key[i] != key)
    {
        i = (i + 1u) & ((1u << MZ_BITS) - 1u);
    }
    return i;
}

static __attribute__((noinline)) void memo_unit(WfEngine* eng, uint32_t p, uint32_t e, uint32_t mc0)
{
    const uint8_t* const k = eng->tile->kind;
    const uint32_t* const d = eng->tile->data;
    // Closers, empty statements and `((void)0);` decide nothing.
    if (e > p + 1u && k[p] != WF_TOK_RBRACE && !(e == p + 9u && k[p] == WF_TOK_LPAREN && k[p + 5u] == WF_TOK_INT && k[p + 2u] == WF_TOK_LPAREN))
    {
        if (mz_set[0] == NULL)
        {
            for (uint32_t i = 0u; i < MZ_K; i += 1u)
            {
                mz_set[i] = calloc(1u, sizeof(MzSet));
            }
        }
        uint64_t h[MZ_K];
        for (uint32_t i = 0u; i < MZ_K; i += 1u)
        {
            h[i] = 0x9E3779B97F4A7C15u + i;
        }
        uint32_t sid = 0u;
        for (uint32_t t = p; t < e; t += 1u)
        {
            for (uint32_t i = 0u; i < MZ_K; i += 1u)
            {
                h[i] = mz_mix(h[i], k[t]);
            }
            if (k[t] == WF_TOK_IDENT)
            {
                const bool mem = t > p && (k[t - 1u] == WF_TOK_ARROW || k[t - 1u] == WF_TOK_DOT);
                if (!mem)
                {
                    const WfBind b = eng->binds[d[t]];
                    const uint32_t lo = (uint32_t)b;
                    const uint32_t reg = (lo & 15u) == WF_REG_RBP ? 1u : 0u;
                    const uint32_t form = (lo & 0xf0u) | reg;
                    // A callee's signature half matters too.
                    const uint64_t sig = wf_bind_sym_kind(b) == WF_SYM_FUNC ? (b >> 32) : 0u;
                    h[1] = mz_mix(h[1], form);
                    h[2] = mz_mix(h[2], ((uint64_t)(lo & ~15u) | reg) ^ (sig << 32));
                    h[3] = mz_mix(h[3], ((uint64_t)(lo & ~15u) | reg) ^ (sig << 32));
                    h[4] = mz_mix(h[4], ((uint64_t)(lo & ~15u) | reg) ^ (sig << 32));
                    h[5] = mz_mix(h[5], ((uint64_t)(lo & ~15u) | reg) ^ (sig << 32));
                    sid = (b & BUSTER_WF_VAL_FAST_LOCAL) != 0u || (lo >> 8) != 0u ? wf_val_struct_id(b) : 0u;
                }
                else
                {
                    uint32_t mty = 0xffffffffu;
                    if (sid != 0u)
                    {
                        const WfVal mf = wf_member_lookup(eng, sid, d[t]);
                        mty = (uint32_t)mf;
                        sid = wf_val_struct_id(mf);
                    }
                    h[3] = mz_mix(h[3], mty);
                    h[4] = mz_mix(h[4], mty);
                    h[5] = mz_mix(h[5], ((uint64_t)d[t] << 32) | mty);
                }
            }
            else if (k[t] == WF_TOK_INT || k[t] == WF_TOK_CHAR)
            {
                h[4] = mz_mix(h[4], d[t]);
                h[5] = mz_mix(h[5], d[t]);
            }
        }
        uint64_t ops = 0x1234567u;
        for (uint32_t m = mc0; m < eng->mop_count; m += 1u)
        {
            const uint32_t lo = (uint32_t)eng->mops[m];
            // Operation, size, condition, flags; registers only where they are scratch registers.
            const uint32_t dst = (lo >> 8) & 15u;
            const uint32_t src = (lo >> 12) & 15u;
            const uint32_t cd = dst == WF_REG_RBX || dst >= WF_REG_R12 ? 0u : dst + 1u;
            const uint32_t cs = src == WF_REG_RBX || src >= WF_REG_R12 ? 0u : src + 1u;
            ops = mz_mix(ops, (lo & 0xff00ffu) | (cd << 24) | ((uint64_t)cs << 32));
        }
        ops |= 1u;
        const uint32_t n = e - p;
        mz_units += 1u;
        mz_toks += n;
        mz_mops += eng->mop_count - mc0;
        mz_len[n <= 4u ? 0u : n <= 8u ? 1u : n <= 16u ? 2u : n <= 32u ? 3u : n <= 64u ? 4u : 5u] += n;
        for (uint32_t i = 0u; i < MZ_K; i += 1u)
        {
            const uint32_t at = mz_find(mz_set[i], h[i]);
            const bool hit = mz_set[i]->key[at] != 0u;
            const bool same = hit && mz_set[i]->ops[at] == ops;
            mz_hit[i] += hit;
            mz_hit_toks[i] += hit ? n : 0u;
            mz_hit_mops[i] += hit ? eng->mop_count - mc0 : 0u;
            mz_same[i] += same;
            mz_same_toks[i] += same ? n : 0u;
            mz_streak_break[i] += mz_last[i] != (uint8_t)same;
            mz_last[i] = (uint8_t)same;
            mz_set[i]->key[at] = h[i];
            mz_set[i]->ops[at] = ops;
        }
    }
}
