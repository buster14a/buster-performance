// Compares the chain's micro-ops with today's, statement by statement (expression statements only, from tree2's dump).
#pragma once
typedef struct { uint32_t n_st, n_mop; const uint32_t (*st)[2]; const uint64_t* m; } Fm;
static Fm* fmops; static uint32_t chf[MAXN + PAD], cht[MAXN + PAD];
static uint64_t cm_all, cm_clean, cm_same, cm_sameops, cm_part, cm_mops, cm_toks, cm_ctoks, cm_stoks, cm_ret, cm_shown;
static uint64_t cm_first[256]; static uint32_t cm_nf;
static void cmp_open(const char* corpus, const Wfr* w)
{
    char name[256]; snprintf(name, sizeof name, DATA "/%s.mops", corpus);
    int fd = open(name, O_RDONLY); struct stat sb; if (fd < 0 || fstat(fd, &sb) != 0) { perror(name); exit(2); }
    const uint8_t* p = mmap(NULL, (size_t)sb.st_size, PROT_READ, MAP_PRIVATE, fd, 0), *e = p + sb.st_size;
    cm_nf = w->h.n_funcs; fmops = calloc(w->h.n_funcs, sizeof(Fm)); uint32_t at = 0, got = 0;
    while (p < e)
    {
        const uint32_t* h = (const uint32_t*)p; uint32_t g = at;
        while (g < w->h.n_funcs && (w->f[g].fn_id != h[0] || w->f[g].tok_count != h[1])) g += 1;
        if (g < w->h.n_funcs) { fmops[g] = (Fm){ h[2], h[3], (const uint32_t (*)[2])(p + 16), (const uint64_t*)(p + 16 + 8ull * h[2]) }; at = g + 1; got += 1; }
        p += 16 + 8ull * h[2] + 8ull * h[3];
    }
    printf("micro-ops of %u of %u functions\n", got, w->h.n_funcs);
}
static uint32_t cm_from;
static void cm_print(const char* t, const uint64_t* m, uint32_t n) { printf("   %s:", t); for (uint32_t i = cm_from; i < n && i < cm_from + 9; i += 1) printf(" %u/%u d%u s%u a%u f%u %x |", (uint32_t)m[i] & 63, (uint32_t)(m[i] >> 6) & 3, (uint32_t)(m[i] >> 8) & 15, (uint32_t)(m[i] >> 12) & 15, (uint32_t)(m[i] >> 16) & 15, (uint32_t)(m[i] >> 20) & 0xfff, (uint32_t)(m[i] >> 32)); printf("\n"); }
static uint32_t cm_show = 0;
// A place that the chain or today's function took for itself has no number here: the displacement doesn't count.
#define OWNP(a) ((uint32_t)((a) >> 32) - 0x51070000u < 0x10000u || (uint32_t)((a) >> 32) - 0xcf000000u < 0x01000001u)
#define JUMPY(a) (((a) & 63) == WF_MOP_LABEL || ((a) & 63) == WF_MOP_JMP_REL32 || ((a) & 63) == WF_MOP_JCC_REL32) /* labels have other numbers */
#define SAME(a, b) ((a) == (b) || (JUMPY(a) && (uint32_t)(a) == (uint32_t)(b)) || (OWNP(a) && (uint32_t)(a) == (uint32_t)(b)))
static uint64_t lw_all[4096], lw_ok[4096], lw_st, lw_sok; // by cause: how many left in compared statements, and in how many of them the statement is the same throughout
static uint32_t cm_only;
static uint32_t htok(uint32_t h) { const uint32_t c = LS.R[h] & 63; return c == C_V || c == C_ARG1 || c == C_ARGE ? vtok[LS.O[h]] : c == C_XTRA ? LS.F[h] - 1u : c == C_SEP || c == C_COND || c == C_RET || c == C_INITC ? vtok[LS.X[h]] : LS.O[h]; }
static uint64_t lw_mine, lw_today; // micro-ops of those statements, without jumps and labels
static uint64_t lw_bag; // the same micro-ops in another order: an argument at hand is saved behind the computed ones
static bool cm_bag(const uint64_t* m, uint32_t nm, const uint64_t* t, uint32_t nt)
{
    static uint8_t used[4096]; if (nt > 4096) return false; memset(used, 0, nt); uint32_t left = nm;
    for (uint32_t i = 0; i < nm; i += 1) { uint32_t j = 0; while (j < nt && (used[j] || !SAME(m[i], t[j]))) j += 1; if (j == nt) return false; used[j] = 1; left -= 1; }
    for (uint32_t j = 0; j < nt; j += 1) if (!used[j] && !(((t[j] >> 20) & 15) != 0 || (t[j] & 63) == WF_MOP_JMP_REL32)) return false;
    return left == 0;
}
// Whole functions: every statement with its declarations, heads and lists, the micro-ops without jumps and labels (ctl3.h compares those).
static uint64_t fw_tk[2]; static uint32_t* fw_ftk;
static uint8_t* fw_state; static char (*fw_why)[24]; static uint32_t* fw_left; static uint64_t fw_wide, fw_st, fw_same, fw_stl, fw_samel;
#define JUMPS(a) ((((a) >> 20) & 6) != 0 && (((a) & 63) == WF_MOP_LABEL || ((a) & 63) == WF_MOP_JMP_REL32 || ((a) & 63) == WF_MOP_JCC_REL32))
static uint32_t fw_a, fw_b; typedef struct { uint64_t* m; uint32_t n, c; } Ops; static Ops *fw_mm, *fw_tt; // of heads and ends of blocks: a for's step stands behind its body in today's
static void fw_keep(Ops* o, const uint64_t* m, uint32_t n) { if (o->n + n > o->c) { o->c = 2 * (o->n + n) + 16; o->m = realloc(o->m, 8ull * o->c); } memcpy(o->m + o->n, m, 8ull * n); o->n += n; }
static void fw_take(uint32_t nf, uint32_t fi, const uint64_t* m, uint32_t nm, const uint64_t* t, uint32_t nt, uint32_t nw, const char* why, uint8_t k0)
{
    static uint64_t a[4096], b[1u << 16]; uint32_t na = 0, nb = 0;
    if (fw_state == NULL) { fw_state = calloc(nf, 1); fw_why = calloc(nf, 24); fw_left = calloc(nf, 4); fw_ftk = calloc(nf, 4); fw_mm = calloc(nf, sizeof(Ops)); fw_tt = calloc(nf, sizeof(Ops)); }
    if (nt > 1u << 16) nt = 0;
    fw_tk[nw != 0] += fw_b - fw_a; fw_ftk[fi] += fw_b - fw_a;
    for (uint32_t i = 0; i < nm; i += 1) if (!JUMPS(m[i])) a[na++] = m[i];
    for (uint32_t i = 0; i < nt; i += 1) if (!JUMPS(t[i])) b[nb++] = t[i];
    for (uint32_t side_ = 0; side_ < 2; side_ += 1) { uint64_t* const b_ = side_ ? a : b; uint32_t* const n_ = side_ ? &na : &nb; uint32_t z = 0; for (uint32_t i = 0; i < *n_; i += 1) { const uint64_t x = b_[i], y = i + 1 < *n_ ? b_[i + 1] : 0; const uint32_t d = (uint32_t)(x >> 8) & 15; if ((x & 0xff) == (WF_MOP_MOV_RI32 | 2u << 6) && (int64_t)x >= 0 && (y & 0xff) == (56 | 3u << 6) && ((y >> 8) & 15) == d && ((y >> 12) & 15) == d) { b_[z++] = x ^ (1u << 6); i += 1; fw_wide += 1; } else b_[z++] = x; } *n_ = z; } // today's: mov r32, c; movsxd r64, r32 for a constant that the chain widens itself
    bool same = na == nb; for (uint32_t i = 0; same && i < na; i += 1) same = SAME(a[i], b[i]);
    if (!same && na == nb) same = cm_bag(a, na, b, nb);
    if (!same && (k0 == 86 || k0 == 19)) { fw_keep(&fw_mm[fi], a, na); fw_keep(&fw_tt[fi], b, nb); fw_state[fi] |= 8; if (k0 == 19) return; fw_state[fi] |= 1; fw_left[fi] += nw != 0; return; }
    fw_state[fi] |= 1; fw_left[fi] += nw != 0; fw_st += 1; fw_same += same; fw_stl += nw != 0; fw_samel += nw != 0 && same;
    if (!same)
    {
        char s[24]; if (nw != 0) { uint32_t j = 0; while (why[j] != 0 && why[j] != ' ' && j < 20) { s[j] = why[j]; j += 1; } s[j] = 0; } else snprintf(s, sizeof s, "none left, kind %u", k0);
        static uint32_t shown, skip; const char* want = getenv("FWSHOW"); if (want != NULL && strncmp(s, want, strlen(want)) == 0 && skip++ % 97 == 0 && shown++ < 7) { uint32_t i = 0; while (i < na && i < nb && SAME(a[i], b[i])) i += 1; cm_from = i < 2 ? 0 : i - 2; printf("  FW %s:", s); for (uint32_t x = fw_a; x < fw_a + 24 && x < fw_b; x += 1) printf(" %u", K[x]); printf("\n"); cm_print("mine ", a, na); cm_print("today", b, nb); }
        if ((fw_state[fi] & 2) != 0 && strcmp(s, fw_why[fi]) != 0) fw_state[fi] |= 4;
        if ((fw_state[fi] & 2) == 0) strcpy(fw_why[fi], s);
        fw_state[fi] |= 2;
    }
}
static void fw_report(uint32_t nf)
{
    uint32_t all = 0, same = 0, none = 0, several = 0, samel = 0; struct { char s[24]; uint32_t n; } t[256]; uint32_t n = 0;
    for (uint32_t i = 0; i < nf; i += 1)
    {
        if (fw_state == NULL || (fw_state[i] & 1) == 0) continue;
        if ((fw_state[i] & 8) != 0 && !(fw_mm[i].n == fw_tt[i].n && cm_bag(fw_mm[i].m, fw_mm[i].n, fw_tt[i].m, fw_tt[i].n))) { static uint32_t shown, skip; if (getenv("FWFOR") != NULL && skip++ % 41 == 0 && shown++ < 8) { cm_from = 0; printf("  FOR\n"); cm_print("mine ", fw_mm[i].m, fw_mm[i].n); cm_print("today", fw_tt[i].m, fw_tt[i].n); } if ((fw_state[i] & 2) == 0) strcpy(fw_why[i], "a for's head or end"); else fw_state[i] |= 4; fw_state[i] |= 2; }
        all += 1; same += (fw_state[i] & 2) == 0; none += fw_left[i] == 0; samel += fw_left[i] != 0 && (fw_state[i] & 2) == 0; several += (fw_state[i] & 4) != 0;
        if ((fw_state[i] & 6) == 2) { uint32_t z = 0; while (z < n && strcmp(t[z].s, fw_why[i]) != 0) z += 1; if (z == n && n < 256) { strcpy(t[n].s, fw_why[i]); t[n++].n = 0; } if (z < 256) t[z].n += 1; }
    }
    printf("whole functions: %u, the same micro-ops throughout in %u (%.1f%%); no operator leaves in %u, and of the other %u %u are the same; %u differ for one cause, %u for several\n", all, same, 100.0 * same / (all ? all : 1), none, all - none, samel, all - same - several, several);
    uint64_t ft = 0; for (uint32_t i = 0; i < nf; i += 1) if (fw_state != NULL && (fw_state[i] & 1) != 0 && fw_left[i] == 0) ft += fw_ftk[i];
    printf("  tokens: %lu in statements without an operator that left, %lu in those with one; %lu in functions without one\n", fw_tk[0], fw_tk[1], ft);
    printf("  their statements of every sort: %lu, the same %lu (%.1f%%); with operators that left %lu, the same %lu (%.1f%%)\n  the one cause:", fw_st, fw_same, 100.0 * fw_same / fw_st, fw_stl, fw_samel, 100.0 * fw_samel / (fw_stl ? fw_stl : 1));
    for (uint32_t k = 0; k < 14 && k < n; k += 1) { uint32_t b = 0; for (uint32_t i = 1; i < n; i += 1) if (t[i].n > t[b].n) b = i; if (t[b].n == 0) break; printf(" %s %u |", t[b].s, t[b].n); t[b].n = 0; }
    printf("\n");
}

static void cmp_chunk(uint32_t n)
{
    static uint32_t hrow[MAXN + PAD], kn[G_N]; static uint8_t hesc[MAXN + PAD]; static uint16_t hwhy[MAXN + PAD];
    memset(kn, 0, sizeof kn);
    for (uint32_t h = 0; h < LS.n; h += 1) { const uint32_t g = tabG[LS.R[h] & 63]; hesc[h] = 0; if (g < G_N) { hesc[h] = g == G_OTHER ? (!leaving ? 2 : LS.R[h] == C_XTRA || LS.R[h] == C_OPENI ? 0 : 1) : escf[g][kn[g]]; hwhy[h] = escw[g][kn[g]]; kn[g] += 1; } if (tabN[LS.R[h] & 63] != 0) { hrow[rowi[h]] = h + 1; if (tabN[LS.R[h] & 63] == 2) hrow[rowi[h] + 1] = h + 1; } }
    uint32_t r = 1; const uint32_t R_ = nrows;
    for (uint32_t a = 0; a < n;)
    {
        // The next statement of today's: chunk places [a, b).
        const uint32_t fi = chf[a], t0 = cht[a]; const Fm* f = &fmops[fi]; uint32_t b = a + 1;
        uint32_t lo = 0, hi = f->n_st; while (lo < hi) { const uint32_t m = (lo + hi) / 2; if (f->st[m][0] <= t0) lo = m + 1; else hi = m; }
        const uint32_t s = lo; // the one behind
        const uint32_t tend = s < f->n_st ? f->st[s][0] : ~0u;
        while (b < n && chf[b] == fi && cht[b] < tend) b += 1;
        static uint64_t mine[4096]; uint32_t nm = 0; static uint32_t own[4096]; static uint16_t ws[256]; uint32_t nw = 0; bool clean = true, oth = false;
        // rows in order: a statement's are neighbours
        while (r <= R_ && hrow[r] != 0 && htok(hrow[r] - 1) < b)
        {
            const uint32_t h = hrow[r] - 1;
            clean &= hesc[h] == 0; oth |= hesc[h] == 2;
            if (hesc[h] == 1 && nw < 256 && (nw == 0 || r == 1 || hrow[r - 1] != hrow[r])) ws[nw++] = hwhy[h];
            const bool far_ = (rows[r][0] & 0xff) == LV_MARK; const uint64_t* src = far_ ? side + (rows[r][0] >> 32) : rows[r]; const uint32_t ns = far_ ? (uint32_t)(rows[r][0] >> 8) & 0xffffff : 4;
            for (uint32_t j = 0; j < ns; j += 1) if (src[j] != 0 && nm < 4096) { own[nm] = h; mine[nm++] = src[j]; }
            r += 1;
        }
        const uint8_t k0 = K[a];
        fw_a = a; fw_b = b; if (leaving && s != 0 && f->n_mop != 0 && f->st[s - 1][0] == t0) fw_take(cm_nf, fi, mine, nm, f->m + f->st[s - 1][1], (s < f->n_st ? f->st[s][1] : f->n_mop) - f->st[s - 1][1], nw, whys[ws[0]].s, k0);
        const bool expr = s != 0 && f->st[s - 1][0] == t0 && (k0 == 1 || k0 == 16 || k0 == 58 || k0 == 62 || k0 == 63 || k0 == 82 || k0 == 83 || k0 == 85) && !GETB(dropb, a) && f->n_mop != 0;
        if (expr)
        {
            cm_all += 1; cm_toks += b - a;
            if (clean || (leaving && !oth))
            {
                const uint64_t* th = f->m + f->st[s - 1][1]; uint32_t nt = (s < f->n_st ? f->st[s][1] : f->n_mop) - f->st[s - 1][1]; while (k0 == 85 && nt != 0 && (th[0] & 63) == WF_MOP_LABEL) { th += 1; nt -= 1; }
                uint32_t i = 0; while (i < nm && i < nt && SAME(mine[i], th[i])) i += 1;
                bool rest = i == nm; for (uint32_t j = i; rest && j < nt; j += 1) rest = ((th[j] >> 20) & 15) != 0 || (th[j] & 63) == WF_MOP_JMP_REL32;
                if (!clean)
                {
                    if (!rest && cm_bag(mine, nm, th, nt)) { lw_bag += 1; rest = true; }
                    lw_st += 1; lw_sok += rest; lw_mine += nm; if (nt > 1u << 20) nt = 0; for (uint32_t j = 0; j < nt; j += 1) lw_today += ((th[j] >> 20) & 15) == 0 && (th[j] & 63) != WF_MOP_JMP_REL32; for (uint32_t j = 0; j < nm; j += 1) lw_mine -= ((mine[j] >> 20) & 15) != 0 || (mine[j] & 63) == WF_MOP_JMP_REL32; for (uint32_t z = 0; z < nw; z += 1) { lw_all[ws[z]] += 1; lw_ok[ws[z]] += rest; }
                    bool want = getenv("ONLY") == NULL; for (uint32_t z = 0; z < nw; z += 1) want |= strncmp(whys[ws[z]].s, getenv("ONLY") ? getenv("ONLY") : "", strlen(getenv("ONLY") ? getenv("ONLY") : "")) == 0;
                    if (!rest && want && cm_shown < cm_show) { cm_shown += 1; cm_from = i < 2 ? 0 : i - 2; printf("  LEFT %s (%u): differs at %u, tokens:", whys[ws[0]].s, nw, i); for (uint32_t x = a; x < b && x < a + 40; x += 1) printf(" %u", K[x]); printf("\n"); cm_print("mine ", mine, nm); cm_print("today", th, nt); }
                    a = b; continue;
                }
                cm_clean += 1; cm_ctoks += b - a; cm_mops += nm;
                uint32_t q = 0; while (q < nm && q < nt && (mine[q] & 0xff) == (th[q] & 0xff)) q += 1;
                cm_sameops += q == nm;
                if (rest) { cm_same += 1; cm_stoks += b - a; }
                else if (cm_shown < cm_show && getenv("ONLY") == NULL) { cm_shown += 1; printf("  differs at %u, tokens:", i); for (uint32_t x = a; x < b && x < a + 30; x += 1) printf(" %u", K[x]); printf("\n"); cm_print("mine ", mine, nm); cm_print("today", th, nt); }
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
    if (leaving)
    {
        fw_report(cm_nf);
        printf("statements with operators that left: %lu, the same micro-ops in %lu (%.1f%%), %lu of them in another order; micro-ops without jumps: %lu, today %lu\n", lw_st, lw_sok, 100.0 * lw_sok / lw_st, lw_bag, lw_mine, lw_today);
        struct { char s[16]; uint64_t a, o; } t[64]; uint32_t n = 0;
        for (uint32_t i = 0; i < nwhy; i += 1) { char nm[16]; uint32_t j = 0; while (whys[i].s[j] != ' ' && whys[i].s[j] != 0 && j < 15) { nm[j] = whys[i].s[j]; j += 1; } nm[j] = 0; uint32_t z = 0; while (z < n && strcmp(t[z].s, nm) != 0) z += 1; if (z == n) { strcpy(t[n].s, nm); t[n].a = t[n].o = 0; n += 1; } t[z].a += lw_all[i]; t[z].o += lw_ok[i]; }
        for (uint32_t i = 0; i < n; i += 1) printf("   %s %lu of %lu |", t[i].s, t[i].o, t[i].a); printf("\n");
        for (uint32_t k = 0; k < 24; k += 1) { uint32_t b = 0; for (uint32_t i = 1; i < nwhy; i += 1) if (lw_all[i] - lw_ok[i] > lw_all[b] - lw_ok[b]) b = i; printf("   %lu of %lu differ: %s\n", lw_all[b] - lw_ok[b], lw_all[b], whys[b].s); lw_all[b] = lw_ok[b]; }
    }
}
