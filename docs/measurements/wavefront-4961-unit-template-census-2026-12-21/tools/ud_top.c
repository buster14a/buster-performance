// Second analyzer for the unit dump census (buster#4961). Counts only. It asks what a finite table of templates covers:
// in the same file (learned while compiling, or known beforehand) and in another file (a table built into the compiler),
// how predictable the hit-or-miss guard is, and which templates lead.
// Build: clang -O2 -Wall -Wextra -Werror ud_top.c -o ud_top     Run: ud_top TEST.ud [TRAIN.ud]
#define main ud_analyze_main
#include "ud_analyze.c"
#undef main

typedef struct File File;
struct File
{
    Unit* units;
    uint64_t* key_t; // kinds + binding class without the type
    uint32_t n;
};

typedef struct Pair Pair;
struct Pair
{
    uint64_t count;
    uint64_t toks;
    uint64_t mops;
    uint64_t pair;
    uint64_t key;
    uint32_t first;
};

static const char* kind_name(uint8_t k)
{
    static char buf[8][8];
    static uint32_t turn = 0u;
    const char* r = NULL;
    switch (k)
    {
        case 1: r = "id"; break;
        case 2: r = "int"; break;
        case 3: r = "str"; break;
        case 4: r = "chr"; break;
        case 5: r = "i64"; break;
        case 6: r = "flt"; break;
        case 16: r = "("; break;
        case 17: r = ")"; break;
        case 18: r = "{"; break;
        case 19: r = "}"; break;
        case 20: r = "["; break;
        case 21: r = "]"; break;
        case 22: r = ";"; break;
        case 23: r = ","; break;
        case 24: r = ":"; break;
        case 25: r = "?"; break;
        case 26: r = "."; break;
        case 27: r = "->"; break;
        case 28: r = "~"; break;
        case 32: r = "="; break;
        case 33: r = "+="; break;
        case 34: r = "-="; break;
        case 38: r = "&="; break;
        case 39: r = "|="; break;
        case 43: r = "||"; break;
        case 44: r = "&&"; break;
        case 45: r = "|"; break;
        case 46: r = "^"; break;
        case 47: r = "&"; break;
        case 48: r = "=="; break;
        case 49: r = "!="; break;
        case 50: r = "<"; break;
        case 51: r = "<="; break;
        case 52: r = ">"; break;
        case 53: r = ">="; break;
        case 54: r = "<<"; break;
        case 55: r = ">>"; break;
        case 56: r = "+"; break;
        case 57: r = "-"; break;
        case 58: r = "*"; break;
        case 59: r = "/"; break;
        case 60: r = "%"; break;
        case 61: r = "!"; break;
        case 62: r = "--"; break;
        case 63: r = "++"; break;
        case 65: r = "void"; break;
        case 66: r = "char"; break;
        case 68: r = "int_"; break;
        case 70: r = "unsigned"; break;
        case 72: r = "struct"; break;
        case 76: r = "static"; break;
        case 78: r = "const"; break;
        case 82: r = "return"; break;
        case 83: r = "if"; break;
        case 84: r = "else"; break;
        case 85: r = "while"; break;
        case 86: r = "for"; break;
        case 87: r = "do"; break;
        case 88: r = "break"; break;
        case 89: r = "continue"; break;
        case 90: r = "switch"; break;
        case 91: r = "case"; break;
        case 92: r = "default"; break;
        case 93: r = "sizeof"; break;
        case 94: r = "goto"; break;
        default:
            turn = (turn + 1u) & 7u;
            snprintf(buf[turn], sizeof(buf[turn]), "#%u", (unsigned)k);
            r = buf[turn];
            break;
    }
    return r;
}

static uint64_t bind_class_t(uint64_t b)
{
    uint64_t c = b & 0xffu;
    if ((b & VAL_FAST) != 0u)
    {
        if ((b & (VAL_LVAL | VAL_IMM)) == 0u)
        {
            c &= ~UINT64_C(0xf);
        }
    }
    else if ((b & 0xfu) == 6u)
    {
        c |= (b & (UINT64_C(1) << 32)) | (b & (UINT64_C(0x3f) << 49)) | (b & (UINT64_C(1) << 55));
    }
    return c;
}

static File load(const char* path)
{
    File r = {0};
    FILE* f = fopen(path, "rb");
    if (f != NULL)
    {
        fseek(f, 0, SEEK_END);
        const long size = ftell(f);
        fseek(f, 0, SEEK_SET);
        uint8_t* buf = (uint8_t*)malloc((size_t)size + 16u);
        const size_t got = fread(buf, 1u, (size_t)size, f);
        fclose(f);
        uint32_t cap = 1u << 16;
        r.units = (Unit*)malloc((size_t)cap * sizeof(Unit));
        size_t off = 0u;
        while (off + 32u <= got)
        {
            uint32_t hdr[8];
            memcpy(hdr, buf + off, 32u);
            const uint32_t ntok = hdr[1], nmop = hdr[2];
            const size_t kbytes = ((size_t)ntok + 7u) & ~(size_t)7u;
            const size_t dbytes = (((size_t)ntok * 4u) + 7u) & ~(size_t)7u;
            if (r.n == cap)
            {
                cap *= 2u;
                r.units = (Unit*)realloc(r.units, (size_t)cap * sizeof(Unit));
            }
            Unit* u = &r.units[r.n];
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
            r.n += 1u;
        }
        r.key_t = (uint64_t*)malloc((size_t)r.n * 8u);
        for (uint32_t i = 0u; i < r.n; i += 1u)
        {
            const Unit* u = &r.units[i];
            uint64_t k = 0x5678u;
            for (uint32_t t = 0u; t < u->ntok; t += 1u)
            {
                k = mix(k, u->kinds[t]);
                if (u->kinds[t] == TOK_IDENT && !is_member_tok(u, t) && !is_tag_tok(u, t)) k = mix(k, bind_class_t(u->binds[t]));
            }
            r.key_t[i] = k | 1u;
        }
    }
    return r;
}

static uint64_t unit_key(const File* f, uint32_t i, uint32_t level)
{
    return level == 4u ? f->key_t[i] : f->units[i].key[level];
}

static int cmp_pair_desc(const void* a, const void* b)
{
    const Pair* x = (const Pair*)a;
    const Pair* y = (const Pair*)b;
    return (x->count < y->count) - (x->count > y->count);
}

// The (key, skeleton) pairs of a file's non-trivial units, commonest first.
static Pair* pairs_of(const File* f, uint32_t level, uint32_t* out_n)
{
    Set s;
    set_init(&s);
    Pair* pairs = (Pair*)calloc(f->n, sizeof(Pair));
    uint32_t np = 0u;
    for (uint32_t i = 0u; i < f->n; i += 1u)
    {
        const Unit* u = &f->units[i];
        if (u->cls != 0u && (u->flags & 2u) == 0u)
        {
            const uint64_t key = unit_key(f, i, level);
            const uint64_t pk = mix(key, u->sig[1]) | 1u;
            const uint32_t slot = set_slot(&s, pk);
            if (s.keys[slot] == 0u)
            {
                s.keys[slot] = pk;
                s.vals[slot] = np;
                pairs[np].pair = pk;
                pairs[np].key = key;
                pairs[np].first = i;
                np += 1u;
            }
            Pair* p = &pairs[s.vals[slot]];
            p->count += 1u;
            p->toks += u->ntok;
            p->mops += u->nmop;
        }
    }
    qsort(pairs, np, sizeof(Pair), cmp_pair_desc);
    free(s.keys);
    free(s.vals);
    *out_n = np;
    return pairs;
}

static const char* const level_name[5] = {"kinds", "kinds+class", "+members,literals", "exact", "kinds+class, no types"};

int main(int argc, char** argv)
{
    int rc = 1;
    if (argc > 1)
    {
        const File test = load(argv[1]);
        Share nt = {0};
        for (uint32_t i = 0u; i < test.n; i += 1u)
        {
            if (test.units[i].cls != 0u) share_add(&nt, &test.units[i]);
        }
        static const uint32_t tops[6] = {16u, 64u, 256u, 1024u, 4096u, 0xffffffffu};
        static const uint32_t levels[4] = {0u, 4u, 1u, 2u};

        printf("A. Templates (key + micro-op skeleton, immediates free) of %s, commonest first: what the top N cover\n", argv[1]);
        printf("   `known` counts every unit of a template (a table known beforehand); `learned` leaves out each template's first unit\n");
        printf("   shares of non-trivial units / tokens / micro-ops (%llu / %llu / %llu)\n", (unsigned long long)nt.units,
               (unsigned long long)nt.toks, (unsigned long long)nt.mops);
        for (uint32_t li = 0u; li < 4u; li += 1u)
        {
            uint32_t np = 0u;
            Pair* pairs = pairs_of(&test, levels[li], &np);
            uint32_t reused = 0u, reused3 = 0u;
            for (uint32_t i = 0u; i < np; i += 1u)
            {
                reused += pairs[i].count >= 2u ? 1u : 0u;
                reused3 += pairs[i].count >= 3u ? 1u : 0u;
            }
            printf("%s: %u templates, %u with 2+ units, %u with 3+\n", level_name[levels[li]], np, reused, reused3);
            for (uint32_t t = 0u; t < 6u; t += 1u)
            {
                const uint32_t top = tops[t] < np ? tops[t] : np;
                Share known = {0}, learned = {0};
                for (uint32_t i = 0u; i < top; i += 1u)
                {
                    known.units += pairs[i].count;
                    known.toks += pairs[i].toks;
                    known.mops += pairs[i].mops;
                    learned.units += pairs[i].count - 1u;
                    learned.toks += pairs[i].toks - pairs[i].toks / pairs[i].count;
                    learned.mops += pairs[i].mops - pairs[i].mops / pairs[i].count;
                }
                printf("  top %-6u known %5.1f%% units %5.1f%% tok %5.1f%% mop | learned %5.1f%% units %5.1f%% tok %5.1f%% mop\n", top,
                       pct(known.units, nt.units), pct(known.toks, nt.toks), pct(known.mops, nt.mops), pct(learned.units, nt.units),
                       pct(learned.toks, nt.toks), pct(learned.mops, nt.mops));
            }
            if (levels[li] == 0u)
            {
                printf("  the 30 commonest (kinds key):\n");
                for (uint32_t i = 0u; i < 30u && i < np; i += 1u)
                {
                    const Unit* u = &test.units[pairs[i].first];
                    printf("   %6llu units %4.1f%% tok %2u mops  ", (unsigned long long)pairs[i].count, pct(pairs[i].toks, nt.toks), u->nmop);
                    for (uint32_t k = 0u; k < u->ntok && k < 24u; k += 1u)
                    {
                        printf("%s ", kind_name(u->kinds[k]));
                    }
                    printf("\n");
                }
            }
            free(pairs);
        }

        // B. The guard: is a unit a learned hit (key kinds+class, immediates free)? How well do simple predictors do?
        {
            Set seen;
            set_init(&seen);
            uint8_t* hit = (uint8_t*)calloc(test.n, 1u);
            uint64_t n_nt = 0u, hits = 0u, hit_toks = 0u, hit_mops = 0u;
            uint64_t len_hit_tok[6][2] = {{0}}, len_hit_units[6][2] = {{0}};
            Set occ;
            set_init(&occ);
            for (uint32_t i = 0u; i < test.n; i += 1u)
            {
                const Unit* u = &test.units[i];
                const uint64_t pk = mix(u->key[1], u->sig[1]) | 1u;
                const uint32_t slot = set_slot(&seen, pk);
                const uint32_t os = set_slot(&occ, u->key[1]);
                const uint32_t prior = occ.keys[os] != 0u ? occ.vals[os] : 0u;
                if (u->cls != 0u)
                {
                    n_nt += 1u;
                    if (seen.keys[slot] != 0u && (u->flags & 2u) == 0u)
                    {
                        const uint32_t l = u->ntok <= 4u ? 0u : u->ntok <= 8u ? 1u : u->ntok <= 16u ? 2u : u->ntok <= 32u ? 3u : u->ntok <= 64u ? 4u : 5u;
                        hit[i] = 1u;
                        hits += 1u;
                        hit_toks += u->ntok;
                        hit_mops += u->nmop;
                        len_hit_tok[l][prior < 5u ? 0u : 1u] += u->ntok;
                        len_hit_units[l][prior < 5u ? 0u : 1u] += 1u;
                    }
                }
                seen.keys[slot] = pk;
                occ.keys[os] = u->key[1];
                occ.vals[os] = prior + 1u;
            }
            printf("\nB. Learned hits at key kinds+class, immediates free: %llu of %llu non-trivial units; %.2f tokens and %.2f micro-ops a hit\n",
                   (unsigned long long)hits, (unsigned long long)n_nt, (double)hit_toks / (double)hits, (double)hit_mops / (double)hits);
            printf("   hit tokens by unit length and by the key's earlier occurrences (1-4 earlier; 5 or more):\n");
            {
                static const char* const lname[6] = {"1-4", "5-8", "9-16", "17-32", "33-64", "65+"};
                for (uint32_t l = 0u; l < 6u; l += 1u)
                {
                    printf("   %-6s %7llu units %8llu tok | %7llu units %8llu tok\n", lname[l], (unsigned long long)len_hit_units[l][0],
                           (unsigned long long)len_hit_tok[l][0], (unsigned long long)len_hit_units[l][1], (unsigned long long)len_hit_tok[l][1]);
                }
            }
            // What else a hit changed, by category (flags from bit 8), in shares of hit tokens.
            {
                static const char* const cname[14] = {
                    "local declarations and scopes", "frame slots", "read-only data and constants", "data", "symbols", "relocations",
                    "goto and switch", "patches and function fixups", "function signatures and lazy prototypes", "types", "identifiers",
                    "inline definitions", "raw bytes and assembly", "flushes",
                };
                // Changes a template could carry as parameters: frame slots, read-only data, relocations, patches and fixups.
                const uint32_t param_mask = (1u << 9) | (1u << 10) | (1u << 13) | (1u << 15);
                uint64_t cat_tok[14] = {0}, clean_tok = 0u, param_tok = 0u, by_cls_hit[CLASSES] = {0}, by_cls_param[CLASSES] = {0};
                for (uint32_t i = 0u; i < test.n; i += 1u)
                {
                    const Unit* u = &test.units[i];
                    if (hit[i] != 0u)
                    {
                        const uint32_t ch = u->flags >> 8;
                        for (uint32_t c = 0u; c < 14u; c += 1u)
                        {
                            cat_tok[c] += ((ch >> c) & 1u) != 0u ? u->ntok : 0u;
                        }
                        clean_tok += (u->flags & 1u) != 0u ? u->ntok : 0u;
                        by_cls_hit[u->cls] += u->ntok;
                        if (((u->flags >> 8) << 8 & ~param_mask) == 0u)
                        {
                            param_tok += u->ntok;
                            by_cls_param[u->cls] += u->ntok;
                        }
                    }
                }
                printf("   what else the hits changed, in shares of hit tokens: nothing %.1f%%; nothing but frame slots, read-only data,\n"
                       "   relocations, patches and fixups %.1f%%\n", pct(clean_tok, hit_toks), pct(param_tok, hit_toks));
                for (uint32_t c = 0u; c < 14u; c += 1u)
                {
                    if (cat_tok[c] != 0u) printf("     %-40s %5.1f%%\n", cname[c], pct(cat_tok[c], hit_toks));
                }
                printf("   hit tokens by class (and of those, the share with only such changes):");
                for (uint32_t c = 1u; c < CLASSES - 1u; c += 1u)
                {
                    printf(" %s %.1f%% (%.0f%%)", cls_name[c], pct(by_cls_hit[c], hit_toks), pct(by_cls_param[c], by_cls_hit[c]));
                }
                printf("\n");
            }
            // Runs of hits among non-trivial units.
            {
                uint64_t runs = 0u, run1 = 0u, cur = 0u, flips = 0u;
                uint8_t prev = 2u;
                for (uint32_t i = 0u; i < test.n; i += 1u)
                {
                    if (test.units[i].cls != 0u)
                    {
                        if (prev != 2u && hit[i] != prev) flips += 1u;
                        if (hit[i] != 0u)
                        {
                            cur += 1u;
                        }
                        else if (cur != 0u)
                        {
                            runs += 1u;
                            run1 += cur == 1u ? 1u : 0u;
                            cur = 0u;
                        }
                        prev = hit[i];
                    }
                }
                printf("   runs of hits: %llu, of length 1: %.1f%%; the guard changes direction at %.1f%% of non-trivial units\n",
                       (unsigned long long)runs, pct(run1, runs), pct(flips, n_nt));
            }
            // Predictors of the guard: 2-bit counters indexed by context.
            for (uint32_t mode = 0u; mode < 4u; mode += 1u)
            {
                uint8_t* ctr = (uint8_t*)calloc(1u << 20, 1u);
                uint32_t hist = 0u;
                uint64_t miss = 0u;
                for (uint32_t i = 0u; i < test.n; i += 1u)
                {
                    const Unit* u = &test.units[i];
                    if (u->cls != 0u)
                    {
                        const uint32_t len = u->ntok < 31u ? u->ntok : 31u;
                        uint64_t c = mode;
                        if (mode == 1u) c = mix(c, hist & 0xffu);
                        if (mode == 2u) c = mix(mix(c, u->kinds[0]), len);
                        if (mode == 3u) c = mix(mix(mix(c, u->kinds[0]), len), hist & 0xffu);
                        const uint32_t idx = (uint32_t)(c >> 20) & 0xfffffu;
                        const bool pred = ctr[idx] >= 2u;
                        miss += pred != (hit[i] != 0u) ? 1u : 0u;
                        if (hit[i] != 0u)
                        {
                            ctr[idx] += ctr[idx] < 3u ? 1u : 0u;
                        }
                        else
                        {
                            ctr[idx] -= ctr[idx] > 0u ? 1u : 0u;
                        }
                        hist = (hist << 1) | hit[i];
                    }
                }
                static const char* const mname[4] = {"one counter", "last 8 guards", "first kind and length", "first kind, length and last 8 guards"};
                printf("   guard predicted by %-38s misses %.1f%% of non-trivial units\n", mname[mode], pct(miss, n_nt));
                free(ctr);
            }
        }

        // C. A table built from another file.
        if (argc > 2)
        {
            const File train = load(argv[2]);
            printf("\nC. A table built from %s (its commonest templates), used on %s\n", argv[2], argv[1]);
            printf("   hit: the unit's key and skeleton are in the table; wrong: its key is, with other skeletons only\n");
            static const uint32_t xl[2] = {0u, 4u};
            for (uint32_t li = 0u; li < 2u; li += 1u)
            {
                uint32_t np = 0u;
                Pair* pairs = pairs_of(&train, xl[li], &np);
                printf("%s: %u templates in the training file\n", level_name[xl[li]], np);
                for (uint32_t t = 1u; t < 6u; t += 1u)
                {
                    const uint32_t top = tops[t] < np ? tops[t] : np;
                    Set sp, sk;
                    set_init(&sp);
                    set_init(&sk);
                    for (uint32_t i = 0u; i < top; i += 1u)
                    {
                        sp.keys[set_slot(&sp, pairs[i].pair)] = pairs[i].pair;
                        sk.keys[set_slot(&sk, pairs[i].key)] = pairs[i].key;
                    }
                    Share hit = {0}, wrong = {0};
                    for (uint32_t i = 0u; i < test.n; i += 1u)
                    {
                        const Unit* u = &test.units[i];
                        if (u->cls != 0u)
                        {
                            const uint64_t key = unit_key(&test, i, xl[li]);
                            const uint64_t pk = mix(key, u->sig[1]) | 1u;
                            if (sp.keys[set_slot(&sp, pk)] == pk)
                            {
                                share_add(&hit, u);
                            }
                            else if (sk.keys[set_slot(&sk, key)] == key)
                            {
                                share_add(&wrong, u);
                            }
                        }
                    }
                    printf("  top %-6u hit %5.1f%% units %5.1f%% tok %5.1f%% mop | wrong %5.1f%% units %5.1f%% tok\n", top, pct(hit.units, nt.units),
                           pct(hit.toks, nt.toks), pct(hit.mops, nt.mops), pct(wrong.units, nt.units), pct(wrong.toks, nt.toks));
                    free(sp.keys);
                    free(sp.vals);
                    free(sk.keys);
                    free(sk.vals);
                }
                free(pairs);
            }
        }
        rc = 0;
    }
    else
    {
        fprintf(stderr, "usage: ud_top TEST.ud [TRAIN.ud]\n");
    }
    return rc;
}
