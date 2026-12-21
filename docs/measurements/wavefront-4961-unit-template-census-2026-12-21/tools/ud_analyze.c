// Analyzer for the unit dump census (c_wavefront_unit_dump.h, buster#4961). Counts only.
// Question: when a unit of the statement loop repeats an earlier unit's shape, does it emit the same micro-ops up to
// parameters, and how fine must the shape key be? It keys every unit at four levels, compares its micro-ops with every
// earlier unit of the same key at four strictness levels, and reports shares by units, tokens and micro-ops.
// Build: clang -O2 -Wall -Wextra -Werror ud_analyze.c -o ud_analyze
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    TOK_IDENT = 1, TOK_INT = 2, TOK_STR = 3, TOK_CHAR = 4, TOK_INT64 = 5, TOK_FLOAT = 6,
    TOK_LPAREN = 16, TOK_RPAREN = 17, TOK_LBRACE = 18, TOK_RBRACE = 19, TOK_SEMI = 22, TOK_COLON = 24,
    TOK_DOT = 26, TOK_ARROW = 27,
    TOK_KW_VOID = 65, TOK_KW_STRUCT = 72, TOK_KW_UNION = 73, TOK_KW_ENUM = 74,
    TOK_KW_RETURN = 82, TOK_KW_IF = 83, TOK_KW_ELSE = 84, TOK_KW_WHILE = 85, TOK_KW_FOR = 86, TOK_KW_DO = 87,
    TOK_KW_BREAK = 88, TOK_KW_CONTINUE = 89, TOK_KW_SWITCH = 90, TOK_KW_CASE = 91, TOK_KW_DEFAULT = 92, TOK_KW_GOTO = 94,
};

#define MOP_FLAG_RELOC 1u
#define MOP_FLAG_BRANCH 2u
#define MOP_FLAG_LABEL 4u
#define MOP_FLAG_RAW 8u
#define VAL_LVAL 0x10u
#define VAL_IMM 0x20u
#define VAL_STACK 0x40u
#define VAL_FAST 0x80u

#define KEYS 4u  // 0 kinds; 1 kinds + binding classes; 2 + member identities and literal values; 3 + identifier identities
#define MATCH 4u // 0 same micro-ops (labels made relative); 1 immediates free; 2 registers and immediates free; 3 same count
#define SET_CAP (1u << 21)
#define CLASSES 8u

typedef struct Unit Unit;
struct Unit
{
    const uint8_t* kinds;
    const uint32_t* datas;
    const uint64_t* binds;
    const uint64_t* mops;
    uint32_t ntok;
    uint32_t nmop;
    uint32_t lbl0;
    uint32_t nlbl;
    uint32_t flags;
    uint32_t fn_seq;
    uint32_t cls;
    uint64_t key[KEYS];
    uint64_t sig[MATCH];
};

typedef struct Set Set;
struct Set
{
    uint64_t* keys;
    uint32_t* vals;
};

static const char* const cls_name[CLASSES] = {"trivial", "expr", "if/while", "return", "decl", "control", "other", ""};
static const char* const key_name[KEYS] = {"kinds", "kinds+class", "+members,literals", "+identifiers (exact)"};
static const char* const match_name[MATCH] = {"same micro-ops", "immediates free", "regs+immediates free", "same count"};

static inline uint64_t mix(uint64_t h, uint64_t v)
{
    h ^= v + UINT64_C(0x9e3779b97f4a7c15) + (h << 6) + (h >> 2);
    h *= UINT64_C(0xff51afd7ed558ccd);
    h ^= h >> 33;
    return h;
}

static void set_init(Set* s)
{
    s->keys = (uint64_t*)calloc(SET_CAP, sizeof(uint64_t));
    s->vals = (uint32_t*)calloc(SET_CAP, sizeof(uint32_t));
}

// Returns the slot of key (never 0 as a key).
static uint32_t set_slot(const Set* s, uint64_t key)
{
    uint32_t i = (uint32_t)(key >> 17) & (SET_CAP - 1u);
    while (s->keys[i] != 0u && s->keys[i] != key)
    {
        i = (i + 1u) & (SET_CAP - 1u);
    }
    return i;
}

static uint32_t classify(const Unit* u)
{
    const uint8_t k = u->kinds[0];
    uint32_t c = 6u;
    static const uint8_t vv0[9] = {TOK_LPAREN, TOK_LPAREN, TOK_KW_VOID, TOK_RPAREN, TOK_LPAREN, TOK_INT, TOK_RPAREN, TOK_RPAREN, TOK_SEMI};
    if (k == TOK_RBRACE || k == TOK_SEMI || k == TOK_LBRACE || k == TOK_KW_BREAK || k == TOK_KW_CONTINUE || k == TOK_KW_ELSE ||
        (u->ntok == 9u && memcmp(u->kinds, vv0, 9u) == 0))
    {
        c = 0u;
    }
    else if (k == TOK_KW_IF || k == TOK_KW_WHILE)
    {
        c = 2u;
    }
    else if (k == TOK_KW_RETURN)
    {
        c = 3u;
    }
    else if (k == TOK_KW_FOR || k == TOK_KW_DO || k == TOK_KW_SWITCH || k == TOK_KW_CASE || k == TOK_KW_DEFAULT || k == TOK_KW_GOTO)
    {
        c = 5u;
    }
    else if (k == TOK_IDENT)
    {
        const uint64_t b = u->binds[0];
        const bool is_typedef = (b & 0x8fu) == 7u;
        c = (u->ntok > 1u && u->kinds[1] == TOK_COLON) ? 5u : is_typedef ? 4u : 1u;
    }
    else if (k >= 60u)
    {
        c = 4u; // a declaration keyword
    }
    else
    {
        c = 1u; // a unary or parenthesized expression statement
    }
    return c;
}

static bool is_member_tok(const Unit* u, uint32_t i)
{
    return i > 0u && (u->kinds[i - 1u] == TOK_ARROW || u->kinds[i - 1u] == TOK_DOT);
}

static bool is_tag_tok(const Unit* u, uint32_t i)
{
    const uint8_t pk = i > 0u ? u->kinds[i - 1u] : 0u;
    return pk == TOK_KW_STRUCT || pk == TOK_KW_UNION || pk == TOK_KW_ENUM || pk == TOK_KW_GOTO;
}

// A binding's class: everything but which register or frame slot, which symbol, which signature.
static uint64_t bind_class(uint64_t b)
{
    uint64_t c = b & UINT64_C(0xffffffff);
    if ((b & VAL_FAST) != 0u)
    {
        if ((b & (VAL_LVAL | VAL_IMM)) == 0u)
        {
            c &= ~UINT64_C(0xf); // a register local: not which register
        }
    }
    else if ((b & 0xfu) == 6u)
    {
        c |= (b & (UINT64_C(1) << 32)) | (b & (UINT64_C(0x3f) << 49)) | (b & (UINT64_C(1) << 55)); // a function: its call form
    }
    return c;
}

static void unit_keys(Unit* u)
{
    uint64_t k0 = 0x1234u, k1 = 0x2345u, k2 = 0x3456u, k3 = 0x4567u;
    for (uint32_t i = 0u; i < u->ntok; i += 1u)
    {
        const uint8_t k = u->kinds[i];
        k0 = mix(k0, k);
        k1 = mix(k1, k);
        k2 = mix(k2, k);
        k3 = mix(k3, k);
        if (k == TOK_IDENT)
        {
            if (is_member_tok(u, i) || is_tag_tok(u, i))
            {
                k2 = mix(k2, u->datas[i]);
                k3 = mix(k3, u->datas[i]);
            }
            else
            {
                const uint64_t c = bind_class(u->binds[i]);
                k1 = mix(k1, c);
                k2 = mix(k2, c);
                k3 = mix(k3, u->binds[i]);
                k3 = mix(k3, u->datas[i]);
            }
        }
        else if (k >= TOK_INT && k <= TOK_FLOAT)
        {
            k2 = mix(k2, u->datas[i]);
            k3 = mix(k3, u->datas[i]);
        }
    }
    u->key[0] = k0 | 1u;
    u->key[1] = k1 | 1u;
    u->key[2] = k2 | 1u;
    u->key[3] = k3 | 1u;
}

static void unit_sigs(Unit* u)
{
    uint64_t s0 = 0x11u, s1 = 0x22u, s2 = 0x33u, s3 = 0x44u;
    for (uint32_t i = 0u; i < u->nmop; i += 1u)
    {
        const uint64_t m = u->mops[i];
        const uint32_t lo = (uint32_t)m & 0xffffffu;
        const uint32_t fl = (lo >> 20) & 0xfu;
        uint32_t imm = (uint32_t)(m >> 32);
        if ((fl & (MOP_FLAG_LABEL | MOP_FLAG_BRANCH)) != 0u && imm >= u->lbl0 && imm < u->lbl0 + u->nlbl)
        {
            imm = 0x80000000u | (imm - u->lbl0); // a label the unit made: its number within the unit
        }
        s0 = mix(s0, ((uint64_t)imm << 32) | lo);
        s1 = mix(s1, lo);
        s2 = mix(s2, lo & 0xf000ffu);
    }
    s3 = mix(s3, u->nmop);
    u->sig[0] = mix(s0, u->nmop);
    u->sig[1] = mix(s1, u->nmop);
    u->sig[2] = mix(s2, u->nmop);
    u->sig[3] = s3;
}

typedef struct Share Share;
struct Share
{
    uint64_t units;
    uint64_t toks;
    uint64_t mops;
};

static void share_add(Share* s, const Unit* u)
{
    s->units += 1u;
    s->toks += u->ntok;
    s->mops += u->nmop;
}

static double pct(uint64_t a, uint64_t b)
{
    return b != 0u ? 100.0 * (double)a / (double)b : 0.0;
}

static int cmp_u64_desc(const void* a, const void* b)
{
    const uint64_t x = ((const uint64_t*)a)[0];
    const uint64_t y = ((const uint64_t*)b)[0];
    return (x < y) - (x > y);
}

// Greedy cover of every unit's micro-op skeletons by the top N n-grams: how many emissions a set of N compound
// micro-ops would save. The skeleton is the opcode, size and flags (registers and immediates are parameters).
static void superop_cover(const Unit* units, uint32_t n_units, uint32_t n, const uint32_t* tops, uint32_t ntops)
{
    Set grams;
    set_init(&grams);
    uint64_t total_mops = 0u;
    for (uint32_t ui = 0u; ui < n_units; ui += 1u)
    {
        const Unit* u = &units[ui];
        total_mops += u->nmop;
        for (uint32_t i = 0u; i + n <= u->nmop; i += 1u)
        {
            uint64_t g = 0x77u + n;
            for (uint32_t j = 0u; j < n; j += 1u)
            {
                g = mix(g, (uint32_t)u->mops[i + j] & 0xf000ffu);
            }
            g |= 1u;
            const uint32_t s = set_slot(&grams, g);
            grams.keys[s] = g;
            grams.vals[s] += 1u;
        }
    }
    uint32_t distinct = 0u;
    for (uint32_t i = 0u; i < SET_CAP; i += 1u)
    {
        distinct += grams.keys[i] != 0u ? 1u : 0u;
    }
    uint64_t* order = (uint64_t*)malloc((size_t)distinct * 16u);
    uint32_t o = 0u;
    for (uint32_t i = 0u; i < SET_CAP; i += 1u)
    {
        if (grams.keys[i] != 0u)
        {
            order[o * 2u] = grams.vals[i];
            order[o * 2u + 1u] = grams.keys[i];
            o += 1u;
        }
    }
    qsort(order, distinct, 16u, cmp_u64_desc);
    printf("  n=%u: %u distinct n-grams;", n, distinct);
    for (uint32_t t = 0u; t < ntops; t += 1u)
    {
        const uint32_t top = tops[t] < distinct ? tops[t] : distinct;
        for (uint32_t i = 0u; i < SET_CAP; i += 1u)
        {
            grams.vals[i] = 0u;
        }
        for (uint32_t i = 0u; i < top; i += 1u)
        {
            grams.vals[set_slot(&grams, order[i * 2u + 1u])] = 1u;
        }
        uint64_t covered = 0u, emits = 0u;
        for (uint32_t ui = 0u; ui < n_units; ui += 1u)
        {
            const Unit* u = &units[ui];
            uint32_t i = 0u;
            while (i < u->nmop)
            {
                bool hit = false;
                if (i + n <= u->nmop)
                {
                    uint64_t g = 0x77u + n;
                    for (uint32_t j = 0u; j < n; j += 1u)
                    {
                        g = mix(g, (uint32_t)u->mops[i + j] & 0xf000ffu);
                    }
                    g |= 1u;
                    const uint32_t s = set_slot(&grams, g);
                    hit = grams.keys[s] == g && grams.vals[s] != 0u;
                }
                emits += 1u;
                if (hit)
                {
                    covered += n;
                    i += n;
                }
                else
                {
                    i += 1u;
                }
            }
        }
        printf(" top %u cover %.1f%% of micro-ops, emissions x%.3f;", top, pct(covered, total_mops), (double)emits / (double)total_mops);
    }
    printf("\n");
    free(order);
    free(grams.keys);
    free(grams.vals);
}

int main(int argc, char** argv)
{
    int rc = 1;
    FILE* f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    if (f != NULL)
    {
        fseek(f, 0, SEEK_END);
        const long size = ftell(f);
        fseek(f, 0, SEEK_SET);
        uint8_t* buf = (uint8_t*)malloc((size_t)size + 16u);
        const size_t got = fread(buf, 1u, (size_t)size, f);
        fclose(f);
        uint32_t cap = 1u << 16, n = 0u;
        Unit* units = (Unit*)malloc((size_t)cap * sizeof(Unit));
        size_t off = 0u;
        while (off + 32u <= got)
        {
            uint32_t hdr[8];
            memcpy(hdr, buf + off, 32u);
            const uint32_t ntok = hdr[1], nmop = hdr[2];
            const size_t kbytes = ((size_t)ntok + 7u) & ~(size_t)7u;
            const size_t dbytes = (((size_t)ntok * 4u) + 7u) & ~(size_t)7u;
            if (n == cap)
            {
                cap *= 2u;
                units = (Unit*)realloc(units, (size_t)cap * sizeof(Unit));
            }
            Unit* u = &units[n];
            memset(u, 0, sizeof(*u));
            u->kinds = buf + off + 32u;
            u->datas = (const uint32_t*)(buf + off + 32u + kbytes);
            u->binds = (const uint64_t*)(buf + off + 32u + kbytes + dbytes);
            u->mops = (const uint64_t*)(buf + off + 32u + kbytes + dbytes + (size_t)ntok * 8u);
            u->ntok = ntok;
            u->nmop = nmop;
            u->lbl0 = hdr[3];
            u->nlbl = hdr[4];
            u->flags = hdr[5];
            u->fn_seq = hdr[6];
            u->cls = classify(u);
            unit_keys(u);
            unit_sigs(u);
            off += 32u + kbytes + dbytes + (size_t)ntok * 8u + (size_t)nmop * 8u;
            n += 1u;
        }

        Share tot = {0}, by_cls[CLASSES] = {{0}}, same_cls[CLASSES] = {{0}}, flushed = {0};
        for (uint32_t i = 0u; i < n; i += 1u)
        {
            share_add(&tot, &units[i]);
            share_add(&by_cls[units[i].cls], &units[i]);
            if ((units[i].flags & 1u) != 0u) share_add(&same_cls[units[i].cls], &units[i]);
            if ((units[i].flags & 2u) != 0u) share_add(&flushed, &units[i]);
        }
        printf("units %llu, tokens %llu, micro-ops %llu (%.2f tokens and %.2f micro-ops a unit); %llu units flushed the ring inside\n\n",
               (unsigned long long)tot.units, (unsigned long long)tot.toks, (unsigned long long)tot.mops,
               (double)tot.toks / (double)tot.units, (double)tot.mops / (double)tot.units, (unsigned long long)flushed.units);
        printf("1. Classes (a unit is `clean` when it changed nothing but micro-ops, labels and its control frame)\n");
        printf("%-10s %8s %8s %8s %8s %12s\n", "class", "units", "%units", "%tokens", "%mops", "clean %tok");
        for (uint32_t c = 0u; c < CLASSES - 1u; c += 1u)
        {
            printf("%-10s %8llu %7.1f%% %7.1f%% %7.1f%% %11.1f%%\n", cls_name[c], (unsigned long long)by_cls[c].units,
                   pct(by_cls[c].units, tot.units), pct(by_cls[c].toks, tot.toks), pct(by_cls[c].mops, tot.mops),
                   pct(same_cls[c].toks, by_cls[c].toks));
        }

        // 2. Seen and pure shares by key level and match level, over non-trivial units.
        Share nt = {0}, nt_clean = {0};
        Share seen[KEYS] = {{0}}, pure[KEYS][MATCH] = {{{0}}}, serv[KEYS][MATCH] = {{{0}}};
        Share occ[KEYS][3] = {{{0}}};
        uint64_t distinct[KEYS] = {0}, templates[KEYS][MATCH] = {{0}};
        // Hole census for key level 1, immediates free: what explains an immediate that differs from the earlier unit's.
        uint64_t hole_units = 0u, hole_mops = 0u, hole_same = 0u, hole_frame = 0u, hole_lit = 0u, hole_label_in = 0u, hole_label_out = 0u,
                 hole_reloc = 0u, hole_member = 0u, hole_other = 0u, hole_units_all_explained = 0u, hole_toks_all_explained = 0u,
                 hole_toks = 0u;
        Set key_sets[KEYS];
        Set pair_sets[KEYS][MATCH];
        for (uint32_t k = 0u; k < KEYS; k += 1u)
        {
            set_init(&key_sets[k]);
            for (uint32_t m = 0u; m < MATCH; m += 1u)
            {
                set_init(&pair_sets[k][m]);
            }
        }
        for (uint32_t i = 0u; i < n; i += 1u)
        {
            Unit* u = &units[i];
            const bool nontrivial = u->cls != 0u;
            const bool clean = (u->flags & 1u) != 0u && (u->flags & 2u) == 0u;
            if (nontrivial)
            {
                share_add(&nt, u);
                if (clean) share_add(&nt_clean, u);
            }
            for (uint32_t k = 0u; k < KEYS; k += 1u)
            {
                const uint32_t ks = set_slot(&key_sets[k], u->key[k]);
                const uint32_t prior = key_sets[k].keys[ks] != 0u ? key_sets[k].vals[ks] : 0u;
                if (key_sets[k].keys[ks] == 0u)
                {
                    key_sets[k].keys[ks] = u->key[k];
                    distinct[k] += 1u;
                }
                key_sets[k].vals[ks] = prior + 1u;
                if (nontrivial)
                {
                    share_add(&occ[k][prior == 0u ? 0u : prior < 5u ? 1u : 2u], u);
                    if (prior != 0u) share_add(&seen[k], u);
                }
                for (uint32_t m = 0u; m < MATCH; m += 1u)
                {
                    const uint64_t pk = mix(u->key[k], u->sig[m]) | 1u;
                    const uint32_t ps = set_slot(&pair_sets[k][m], pk);
                    const bool had = pair_sets[k][m].keys[ps] != 0u;
                    if (had && nontrivial && (u->flags & 2u) == 0u)
                    {
                        share_add(&pure[k][m], u);
                        if (clean) share_add(&serv[k][m], u);
                        if (k == 1u && m == 1u)
                        {
                            // Compare immediates with the latest earlier unit of the same key and skeleton.
                            const Unit* r = &units[pair_sets[k][m].vals[ps]];
                            bool all = true;
                            hole_units += 1u;
                            hole_toks += u->ntok;
                            for (uint32_t j = 0u; j < u->nmop; j += 1u)
                            {
                                const uint32_t fl = ((uint32_t)u->mops[j] >> 20) & 0xfu;
                                const int32_t iu = (int32_t)(u->mops[j] >> 32);
                                const int32_t ir = (int32_t)(r->mops[j] >> 32);
                                hole_mops += 1u;
                                if (iu == ir)
                                {
                                    hole_same += 1u;
                                }
                                else if ((fl & (MOP_FLAG_LABEL | MOP_FLAG_BRANCH)) != 0u)
                                {
                                    if ((uint32_t)iu - u->lbl0 == (uint32_t)ir - r->lbl0 && (uint32_t)iu >= u->lbl0)
                                    {
                                        hole_label_in += 1u;
                                    }
                                    else
                                    {
                                        hole_label_out += 1u; // a label of an enclosing unit: the control frame explains it
                                    }
                                }
                                else if ((fl & MOP_FLAG_RELOC) != 0u)
                                {
                                    hole_reloc += 1u; // a symbol: the identifier explains it
                                }
                                else
                                {
                                    bool frame = false, lit = false, member = false;
                                    for (uint32_t t = 0u; t < u->ntok; t += 1u)
                                    {
                                        const uint8_t tk = u->kinds[t];
                                        if (tk == TOK_IDENT && !is_member_tok(u, t) && !is_tag_tok(u, t))
                                        {
                                            const uint64_t bu = u->binds[t], br = r->binds[t];
                                            if ((bu & VAL_STACK) != 0u && (int32_t)(bu >> 32) - (int32_t)(br >> 32) == iu - ir) frame = true;
                                            if ((bu & 0x8fu) == 8u || (bu & (VAL_FAST | VAL_IMM)) == (VAL_FAST | VAL_IMM))
                                            {
                                                if ((int32_t)(bu >> 32) - (int32_t)(br >> 32) == iu - ir) lit = true; // an enumeration constant
                                            }
                                        }
                                        else if (tk == TOK_IDENT && is_member_tok(u, t) && u->datas[t] != r->datas[t])
                                        {
                                            member = true;
                                        }
                                        else if ((tk == TOK_INT || tk == TOK_CHAR) && (int32_t)u->datas[t] - (int32_t)r->datas[t] == iu - ir)
                                        {
                                            lit = true;
                                        }
                                    }
                                    if (frame) hole_frame += 1u;
                                    else if (lit) hole_lit += 1u;
                                    else if (member) hole_member += 1u;
                                    else
                                    {
                                        hole_other += 1u;
                                        all = false;
                                    }
                                }
                            }
                            if (all)
                            {
                                hole_units_all_explained += 1u;
                                hole_toks_all_explained += u->ntok;
                            }
                        }
                    }
                    if (!had)
                    {
                        pair_sets[k][m].keys[ps] = pk;
                        templates[k][m] += 1u;
                    }
                    pair_sets[k][m].vals[ps] = i;
                }
            }
        }
        printf("\nnon-trivial units: %llu (%.1f%% of tokens, %.1f%% of micro-ops); clean among them: %.1f%% of their tokens\n",
               (unsigned long long)nt.units, pct(nt.toks, tot.toks), pct(nt.mops, tot.mops), pct(nt_clean.toks, nt.toks));
        printf("\n2. Non-trivial units whose key occurred before (seen), by key level; shares of non-trivial tokens\n");
        printf("%-22s %9s %9s | %10s %10s %10s\n", "key", "distinct", "seen", "index 1", "index 2-5", "index 6+");
        for (uint32_t k = 0u; k < KEYS; k += 1u)
        {
            printf("%-22s %9llu %8.1f%% | %9.1f%% %9.1f%% %9.1f%%\n", key_name[k], (unsigned long long)distinct[k], pct(seen[k].toks, nt.toks),
                   pct(occ[k][0].toks, nt.toks), pct(occ[k][1].toks, nt.toks), pct(occ[k][2].toks, nt.toks));
        }
        printf("\n3. Seen with the same micro-ops as an earlier unit of the key (pure), by how much may differ\n");
        printf("   shares of non-trivial tokens / micro-ops / units; `clean` also requires no other state change\n");
        for (uint32_t k = 0u; k < KEYS; k += 1u)
        {
            for (uint32_t m = 0u; m < MATCH; m += 1u)
            {
                printf("%-22s %-22s pure %5.1f%% tok %5.1f%% mop %5.1f%% units | clean pure %5.1f%% tok %5.1f%% mop | templates %llu\n",
                       key_name[k], match_name[m], pct(pure[k][m].toks, nt.toks), pct(pure[k][m].mops, nt.mops),
                       pct(pure[k][m].units, nt.units), pct(serv[k][m].toks, nt.toks), pct(serv[k][m].mops, nt.mops),
                       (unsigned long long)templates[k][m]);
            }
        }
        printf("\n4. Key kinds+class, immediates free: what explains each micro-op's immediate against the earlier unit's\n");
        printf("   %llu units, %llu micro-ops: same %.1f%%, frame slot %.1f%%, literal or enum %.1f%%, own label %.1f%%, outer label %.1f%%,\n"
               "   symbol %.1f%%, member %.1f%%, unexplained %.1f%%; units with every immediate explained: %.1f%% (%.1f%% of their tokens)\n",
               (unsigned long long)hole_units, (unsigned long long)hole_mops, pct(hole_same, hole_mops), pct(hole_frame, hole_mops),
               pct(hole_lit, hole_mops), pct(hole_label_in, hole_mops), pct(hole_label_out, hole_mops), pct(hole_reloc, hole_mops),
               pct(hole_member, hole_mops), pct(hole_other, hole_mops), pct(hole_units_all_explained, hole_units),
               pct(hole_toks_all_explained, hole_toks));

        // 5. By unit length: where the tokens are and where the pure repeats are (key kinds+class, immediates free).
        printf("\n5. By unit length (non-trivial): share of tokens, and of those the share seen (kinds; kinds+class) and pure (kinds+class, immediates free)\n");
        {
            static const char* const lname[6] = {"1-4", "5-8", "9-16", "17-32", "33-64", "65+"};
            uint64_t lt[6] = {0}, ls0[6] = {0}, ls1[6] = {0}, lp[6] = {0}, lu[6] = {0};
            Set a, b, c;
            set_init(&a);
            set_init(&b);
            set_init(&c);
            for (uint32_t i = 0u; i < n; i += 1u)
            {
                const Unit* u = &units[i];
                const uint32_t l = u->ntok <= 4u ? 0u : u->ntok <= 8u ? 1u : u->ntok <= 16u ? 2u : u->ntok <= 32u ? 3u : u->ntok <= 64u ? 4u : 5u;
                const uint32_t sa = set_slot(&a, u->key[0]);
                const uint32_t sb = set_slot(&b, u->key[1]);
                const uint64_t pk = mix(u->key[1], u->sig[1]) | 1u;
                const uint32_t sc = set_slot(&c, pk);
                if (u->cls != 0u)
                {
                    lt[l] += u->ntok;
                    lu[l] += 1u;
                    if (a.keys[sa] != 0u) ls0[l] += u->ntok;
                    if (b.keys[sb] != 0u) ls1[l] += u->ntok;
                    if (c.keys[sc] != 0u && (u->flags & 2u) == 0u) lp[l] += u->ntok;
                }
                a.keys[sa] = u->key[0];
                b.keys[sb] = u->key[1];
                c.keys[sc] = pk;
            }
            printf("%-7s %8s %9s %12s %18s %10s\n", "tokens", "units", "%tokens", "seen kinds", "seen kinds+class", "pure");
            for (uint32_t l = 0u; l < 6u; l += 1u)
            {
                printf("%-7s %8llu %8.1f%% %11.1f%% %17.1f%% %9.1f%%\n", lname[l], (unsigned long long)lu[l], pct(lt[l], nt.toks),
                       pct(ls0[l], lt[l]), pct(ls1[l], lt[l]), pct(lp[l], lt[l]));
            }
        }

        // 6. Token n-grams inside units: how often has a window of n token kinds occurred before (online)?
        printf("\n6. Windows of n token kinds inside non-trivial units that occurred before in the file (kinds; kinds+class)\n");
        {
            static const uint32_t ns[5] = {2u, 4u, 8u, 12u, 16u};
            for (uint32_t x = 0u; x < 5u; x += 1u)
            {
                const uint32_t w = ns[x];
                Set a, b;
                set_init(&a);
                set_init(&b);
                uint64_t wins = 0u, seen0 = 0u, seen1 = 0u;
                for (uint32_t i = 0u; i < n; i += 1u)
                {
                    const Unit* u = &units[i];
                    for (uint32_t t = 0u; u->cls != 0u && t + w <= u->ntok; t += 1u)
                    {
                        uint64_t g0 = 0x99u + w, g1 = 0xaau + w;
                        for (uint32_t j = 0u; j < w; j += 1u)
                        {
                            const uint8_t k = u->kinds[t + j];
                            g0 = mix(g0, k);
                            g1 = mix(g1, k);
                            if (k == TOK_IDENT && !is_member_tok(u, t + j) && !is_tag_tok(u, t + j)) g1 = mix(g1, bind_class(u->binds[t + j]));
                        }
                        g0 |= 1u;
                        g1 |= 1u;
                        const uint32_t sa = set_slot(&a, g0);
                        const uint32_t sb = set_slot(&b, g1);
                        wins += 1u;
                        if (a.keys[sa] != 0u) seen0 += 1u;
                        if (b.keys[sb] != 0u) seen1 += 1u;
                        a.keys[sa] = g0;
                        b.keys[sb] = g1;
                    }
                }
                printf("  n=%-2u windows %8llu: seen %.1f%% by kinds, %.1f%% by kinds+class\n", w, (unsigned long long)wins, pct(seen0, wins), pct(seen1, wins));
                free(a.keys);
                free(a.vals);
                free(b.keys);
                free(b.vals);
            }
        }

        // 7. Compound micro-ops: greedy cover by the top n-grams of micro-op skeletons.
        printf("\n7. Compound micro-ops: greedy cover of each unit's micro-op skeletons (opcode, size, flags) by the commonest n-grams\n");
        {
            static const uint32_t tops[3] = {16u, 64u, 256u};
            superop_cover(units, n, 2u, tops, 3u);
            superop_cover(units, n, 3u, tops, 3u);
            superop_cover(units, n, 4u, tops, 3u);
        }
        rc = 0;
    }
    else
    {
        fprintf(stderr, "usage: ud_analyze DUMP\n");
    }
    return rc;
}
