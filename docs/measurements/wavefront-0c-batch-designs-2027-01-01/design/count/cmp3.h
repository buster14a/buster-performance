// Compares the chain's micro-ops with today's, statement by statement (expression statements only, from tree2's dump).
#pragma once
typedef struct { uint32_t n_st, n_mop; const uint32_t (*st)[2]; const uint64_t* m; } Fm;
static Fm* fmops; static uint32_t chf[MAXN + PAD], cht[MAXN + PAD];
static uint64_t cm_all, cm_clean, cm_same, cm_sameops, cm_part, cm_mops, cm_toks, cm_ctoks, cm_stoks, cm_ret, cm_shown;
static uint64_t cm_first[256];
static void cmp_open(const char* corpus, const Wfr* w)
{
    char name[256]; snprintf(name, sizeof name, DATA "/%s.mops", corpus);
    int fd = open(name, O_RDONLY); struct stat sb; if (fd < 0 || fstat(fd, &sb) != 0) { perror(name); exit(2); }
    const uint8_t* p = mmap(NULL, (size_t)sb.st_size, PROT_READ, MAP_PRIVATE, fd, 0), *e = p + sb.st_size;
    fmops = calloc(w->h.n_funcs, sizeof(Fm)); uint32_t at = 0, got = 0;
    while (p < e)
    {
        const uint32_t* h = (const uint32_t*)p; uint32_t g = at;
        while (g < w->h.n_funcs && (w->f[g].fn_id != h[0] || w->f[g].tok_count != h[1])) g += 1;
        if (g < w->h.n_funcs) { fmops[g] = (Fm){ h[2], h[3], (const uint32_t (*)[2])(p + 16), (const uint64_t*)(p + 16 + 8ull * h[2]) }; at = g + 1; got += 1; }
        p += 16 + 8ull * h[2] + 8ull * h[3];
    }
    printf("micro-ops of %u of %u functions\n", got, w->h.n_funcs);
}
static void cm_print(const char* t, const uint64_t* m, uint32_t n) { printf("   %s:", t); for (uint32_t i = 0; i < n && i < 14; i += 1) printf(" %u/%u d%u s%u a%u f%u %x |", (uint32_t)m[i] & 63, (uint32_t)(m[i] >> 6) & 3, (uint32_t)(m[i] >> 8) & 15, (uint32_t)(m[i] >> 12) & 15, (uint32_t)(m[i] >> 16) & 15, (uint32_t)(m[i] >> 20) & 0xfff, (uint32_t)(m[i] >> 32)); printf("\n"); }
static uint32_t cm_show = 0;
#define SAME(a, b) ((a) == (b) || ((uint32_t)((a) >> 32) == 0x51070000u && (uint32_t)(a) == (uint32_t)(b)))
static uint32_t htok(uint32_t h) { const uint32_t c = LS.R[h] & 63; return c == C_V || c == C_ARG1 || c == C_ARGE ? vtok[LS.O[h]] : c == C_SEP || c == C_COND || c == C_RET || c == C_INITC ? vtok[LS.X[h]] : LS.O[h]; }
static void cmp_chunk(uint32_t n)
{
    static uint32_t hrow[MAXN + PAD], kn[G_N]; static uint8_t hesc[MAXN + PAD];
    memset(kn, 0, sizeof kn);
    for (uint32_t h = 0; h < LS.n; h += 1) { const uint32_t g = tabG[LS.R[h] & 63]; hesc[h] = 0; if (g < G_N) { hesc[h] = g == G_OTHER ? 2 : escf[g][kn[g]]; kn[g] += 1; } if (tabN[LS.R[h] & 63] != 0) { hrow[rowi[h]] = h + 1; if (tabN[LS.R[h] & 63] == 2) hrow[rowi[h] + 1] = h + 1; } }
    uint32_t r = 1; const uint32_t R_ = nrows;
    for (uint32_t a = 0; a < n;)
    {
        // The next statement of today's: chunk places [a, b).
        const uint32_t fi = chf[a], t0 = cht[a]; const Fm* f = &fmops[fi]; uint32_t b = a + 1;
        uint32_t lo = 0, hi = f->n_st; while (lo < hi) { const uint32_t m = (lo + hi) / 2; if (f->st[m][0] <= t0) lo = m + 1; else hi = m; }
        const uint32_t s = lo; // the one behind
        const uint32_t tend = s < f->n_st ? f->st[s][0] : ~0u;
        while (b < n && chf[b] == fi && cht[b] < tend) b += 1;
        static uint64_t mine[4096]; uint32_t nm = 0; bool clean = true, oth = false;
        // rows in order: a statement's are neighbours
        while (r <= R_ && hrow[r] != 0 && htok(hrow[r] - 1) < b)
        {
            const uint32_t h = hrow[r] - 1;
            clean &= hesc[h] == 0; oth |= hesc[h] == 2;
            for (int j = 0; j < 4; j += 1) if (rows[r][j] != 0 && nm < 4096) mine[nm++] = rows[r][j];
            r += 1;
        }
        const uint8_t k0 = K[a];
        const bool expr = s != 0 && f->st[s - 1][0] == t0 && (k0 == 1 || k0 == 16 || k0 == 58 || k0 == 62 || k0 == 63 || k0 == 82 || k0 == 83 || k0 == 85) && !GETB(dropb, a) && f->n_mop != 0;
        if (expr)
        {
            cm_all += 1; cm_toks += b - a;
            if (clean)
            {
                const uint64_t* th = f->m + f->st[s - 1][1]; uint32_t nt = (s < f->n_st ? f->st[s][1] : f->n_mop) - f->st[s - 1][1]; while (k0 == 85 && nt != 0 && (th[0] & 63) == WF_MOP_LABEL) { th += 1; nt -= 1; }
                uint32_t i = 0; while (i < nm && i < nt && SAME(mine[i], th[i])) i += 1;
                bool rest = i == nm; for (uint32_t j = i; rest && j < nt; j += 1) rest = ((th[j] >> 20) & 15) != 0 || (th[j] & 63) == WF_MOP_JMP_REL32;
                cm_clean += 1; cm_ctoks += b - a; cm_mops += nm;
                uint32_t q = 0; while (q < nm && q < nt && (mine[q] & 0xff) == (th[q] & 0xff)) q += 1;
                cm_sameops += q == nm;
                if (rest) { cm_same += 1; cm_stoks += b - a; }
                else if (cm_shown < cm_show) { cm_shown += 1; printf("  differs at %u, tokens:", i); for (uint32_t x = a; x < b && x < a + 30; x += 1) printf(" %u", K[x]); printf("\n"); cm_print("mine ", mine, nm); cm_print("today", th, nt); }
                else { }
                if (!rest) cm_first[i < nm ? (i < nt ? 1 + (uint32_t)(mine[i] & 63) : 0) : 200] += 1;
            }
        }
        a = b;
    }
    static uint32_t dbg; if (r <= R_ && dbg++ < 4) { const uint32_t h = hrow[r] - 1; printf("stuck at row %u of %u: handle %d class %u token %u of %u, F %u round order; row before: class %u token %u F %u\n", r, R_, (int)h, LS.R[h], htok(h), n, LS.F[h], LS.R[hrow[r-1]-1], htok(hrow[r-1]-1), LS.F[hrow[r-1]-1]); for (uint32_t x = htok(hrow[r-1]-1) - 6; x < LS.F[hrow[r-1]-1] + 6; x += 1) printf(" %u:%u", x, K[x]); printf("\n"); }
}
static void cmp_report(uint64_t toks)
{
    printf("statements of an expression, if, while, return: %lu (%.1f%% of tokens), without an escape %lu (%.1f%%): the same micro-ops %lu (%.1f%% of those), the same operations %lu; %lu micro-ops compared\n", cm_all, 100.0 * cm_toks / toks, cm_clean, 100.0 * cm_ctoks / toks, cm_same, 100.0 * cm_same / (cm_clean ? cm_clean : 1), cm_sameops, cm_mops);
    printf("  first difference at:"); for (int i = 0; i < 256; i += 1) if (cm_first[i]) printf(" %d:%lu", i - 1, cm_first[i]); printf("\n");
}
