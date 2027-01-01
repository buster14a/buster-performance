// What is left of the stream after the rounds, by pattern of classes.
static void names_init(void)
{
    static const char* b[29] = { "=","+=","-=","*=","/=","%=","&=","|=","^=","<<=",">>=","||","&&","|","^","&","==","!=","<",">","<=",">=","<<",">>","+","-","*","/","%" };
    static const char* l[16] = { "SEP","V","(","CP(","[",")","]",",",":","?",".","->","COND","RET","ARG1","BAD" };
    for (int i = 0; i < 64; i++) cname[i] = "??";
    for (int i = 0; i < 16; i++) cname[i] = l[i];
    for (int i = 0; i < 29; i++) cname[16 + i] = b[i];
    static const char* p[] = { "TERN","!","~","-u","+u","*u","&u","CAST","++p","--p","sizeof","p++","p--","OPENI","CLOSE","INITC" };
    for (int i = 0; i < 16; i++) cname[45 + i] = p[i];
}
typedef struct { char s[96]; uint32_t n, t; } Pat; static Pat pats[20000]; static uint32_t npats;
// A plain recursive parser over the same tokens: what the rounds have to find, in the order of the walk.
typedef struct { uint8_t r; uint16_t o, x, f; } RefH;
static RefH RH[MAXN * 2]; static uint32_t nref, rj, rnt; static uint16_t rt[MAXN + PAD], vnum[MAXN + PAD]; static int rerr;
static uint64_t r_missing, r_field, r_order, r_extra, r_all, r_err, r_skipped; static uint32_t shown;
static uint8_t rk_(uint32_t j) { return j < rnt ? K[rt[j]] : 22; }
static uint32_t rtok(uint32_t j) { return rt[j < rnt ? j : rnt]; }
static void remit(uint8_t r, uint32_t o, uint32_t x, uint32_t f) { RH[nref++] = (RefH){ r, (uint16_t)o, (uint16_t)x, (uint16_t)f }; }
static uint32_t r_comma(void); static uint32_t r_assign(int bp);
static bool is_st(uint8_t r) { return r == C_SEP || r == C_COND || r == C_RET || r == C_INITC || r == C_OPENI; }
static bool r_ty(uint32_t j) { const uint32_t t = rtok(j); return ty_of_kind[K[t]] || TD[t]; }
static uint32_t r_postfix(uint32_t v)
{
    if (rk_(rj) == 18 && GETB(openb, rtok(rj)))
    {
        uint8_t r = C_OPENI; uint32_t o = rtok(rj); rj += 1;
        for (;;) { const uint32_t x = r_assign(18); if (rerr) return 0; remit(r, o, x, rtok(rj)); o = rtok(rj); r = C_INITC; rj += 1; if (GETB(closeb, o)) break; if (!GETB(sepb, o)) { rerr = 4; return 0; } }
    }
    for (;;)
    {
        const uint32_t t = rtok(rj);
        switch (rk_(rj))
        {
        case 20: { rj += 1; const uint32_t x = r_comma(); if (rk_(rj) != 21) { rerr = 1; return v; } remit(C_LBK, t, x, rtok(rj) + 1); rj += 1; break; }
        case 26: case 27: rj += 2; remit(rk_(rj - 2) == 26 ? C_DOT : C_ARROW, t, 0xffff, rtok(rj)); break;
        case 62: case 63: rj += 1; remit(rk_(rj - 1) == 62 ? C_PDEC : C_PINC, t, 0xffff, rtok(rj)); break;
        case 16:
        {
            rj += 1; bool first = true;
            while (rk_(rj) != 17 && !rerr) { const uint32_t x = r_assign(18); remit(first ? C_ARG1 : C_V, x, 0xffff, rtok(rj)); first = false; if (rk_(rj) == 23) rj += 1; else if (rk_(rj) != 17) rerr = 2; }
            rj += 1;
            remit(C_CP, t, 0xffff, rtok(rj));
            break;
        }
        default: return v;
        }
        if (rerr) return v;
    }
}
static uint32_t r_unary(void)
{
    const uint32_t t = rtok(rj); const uint8_t c = rk_(rj);
    if (GETB(valb, t) || (c >= 1 && c <= 7 && !r_ty(rj))) { rj += 1; return r_postfix(vnum[t]); }
    uint8_t cl = 0;
    switch (c)
    {
    case 61: cl = C_NOT; break; case 28: cl = C_BNOT; break; case 57: cl = C_NEG; break; case 56: cl = C_POS; break; case 58: cl = C_DEREF; break; case 47: cl = C_ADDR; break; case 63: cl = C_INCP; break; case 62: cl = C_DECP; break;
    case 93: case 100:
    {
        uint32_t d = 0; rj += 1; if (rk_(rj) != 16) { rerr = 3; return 0; }
        for (;; rj += 1) { d += rk_(rj) == 16; d -= rk_(rj) == 17; if (d == 0 || rj >= rnt) break; }
        const uint32_t v = vnum[rtok(rj)]; rj += 1; remit(C_SIZEOF, t, v, rtok(rj)); return v;
    }
    case 16:
        if (r_ty(rj + 1))
        {
            uint32_t d = 0;
            for (;; rj += 1) { d += rk_(rj) == 16; d -= rk_(rj) == 17; if (d == 0 || rj >= rnt) break; }
            const uint32_t pt = rtok(rj); rj += 1;
            if (rk_(rj) == 18 && GETB(openb, rtok(rj))) return r_postfix(vnum[pt]);
            const uint32_t v = r_unary(); remit(C_CAST, pt, v, rtok(rj)); return v;
        }
        else { rj += 1; const uint32_t v = r_comma(); if (rk_(rj) != 17) { rerr = 5; return v; } rj += 1; return r_postfix(v); }
    default: rerr = 6; return 0;
    }
    rj += 1; const uint32_t v = r_unary(); remit(cl, t, v, rtok(rj)); return v;
}
static uint32_t r_assign(int bp)
{
    uint32_t l = r_unary();
    while (!rerr)
    {
        const uint8_t c = rk_(rj); const uint32_t t = rtok(rj);
        if (GETB(sepb, t) || GETB(closeb, t)) return l;
        if (c == 25) { if (20 < bp) return l; rj += 1; const uint32_t a = r_comma(); if (rk_(rj) != 24) { rerr = 7; return l; } remit(C_QUES, t, a, rtok(rj)); rj += 1; const uint32_t b = r_assign(20); remit(C_TERN, t, b, rtok(rj)); continue; }
        if (c < 32 || c > 60) return l;
        const int lv = tabLB[C_BIN + c - 32];
        if (lv < bp) return l;
        rj += 1;
        const uint32_t x = r_assign(c <= 42 ? 18 : lv + 1);
        remit((uint8_t)(C_BIN + c - 32), t, x, rtok(rj));
    }
    return l;
}
static uint32_t r_comma(void) { uint32_t v = r_assign(18); while (!rerr && rk_(rj) == 23 && !GETB(sepb, rtok(rj))) { rj += 1; v = r_assign(18); } return v; }
static uint32_t skip_tok[MAXN]; static uint32_t nskip;
static uint32_t dbg_n;
static void ref_check(uint32_t n, uint32_t s)
{
    dbg_n = n;
    (void)s;
    memset(vnum, 0xff, sizeof vnum);
    for (uint32_t i = 1; i < nval; i += 1) vnum[vtok[i]] = (uint16_t)i;
    rnt = 0; nref = 0; nskip = 0;
    for (uint32_t i = 0; i < n; i += 1) if (!GETB(dropb, i)) rt[rnt++] = (uint16_t)i;
    rt[rnt] = (uint16_t)n;
    rj = 0;
    uint8_t sepc = C_SEP; uint32_t sept = 0xffff, ctl = 0; // the last separator
    uint8_t cst[256]; uint32_t cd = 0;
    while (rj < rnt)
    {
        const uint32_t t = rtok(rj); const uint8_t c = rk_(rj);
        if (GETB(sepb, t)) { sepc = C_INITC; sept = t; rj += 1; continue; }
        if (GETB(openb, t)) { sepc = C_OPENI; sept = t; rj += 1; continue; }
        if (c == 22 || c == 18 || c == 19 || (c >= 84 && c <= 94 && c != 85 && c != 90 && c != 93)) { sepc = C_SEP; sept = t; rj += 1; if (c != 86) continue; }
        if (c == 82) { sepc = C_RET; sept = t; rj += 1; continue; }
        if (c == 83 || c == 85 || c == 90 || c == 86) { if (c != 86) rj += 1; sepc = C_COND; sept = rtok(rj); cst[cd++] = 1; rj += 1; (void)ctl; continue; }
        if (c == 17 && cd != 0) { cd -= 1; sepc = C_SEP; sept = t; rj += 1; continue; }
        if (c == 23) { rj += 1; continue; }
        const uint32_t from = rj, h0 = nref;
        rerr = 0;
        const uint32_t v = r_assign(18);
        if (!rerr && rk_(rj) == 23 && !GETB(sepb, rtok(rj))) { rj += 1; continue; } // the comma operator: only effects
        if (rerr) { r_err += 1; if (shown < 12) { shown += 1; fprintf(stderr, "ref error %d at:", rerr); for (uint32_t q = from > 3 ? from - 3 : 0; q < from + 24 && q < rnt; q += 1) fprintf(stderr, " %s%u", q == rj ? ">" : "", K[rt[q]]); fprintf(stderr, "\n"); } nref = h0; rj = from; uint32_t d = 0; while (rj < rnt && !(rk_(rj) == 22 || rk_(rj) == 18 || (rk_(rj) == 19))) { rj += 1; } (void)d; r_skipped += rj - from; continue; }
        remit(sepc, sept, v, rtok(rj));
    }
}
static uint16_t byo[2][MAXN + PAD];
static uint32_t dbg, dbg_n;
static void ref_cmp(void)
{
    static uint16_t ops[MAXN + PAD][1]; (void)ops;
    memset(byo, 0xff, sizeof byo);
    // Values are found by their number, operators by their token and whether they are the second part of `?:`.
    static uint16_t byv[MAXN + PAD]; memset(byv, 0xff, sizeof byv);
    static uint16_t byx[MAXN + PAD]; memset(byx, 0xff, sizeof byx);
    for (uint32_t i = 0; i < LS.n; i += 1) { const uint8_t r = LS.R[i]; if (r == C_V || r == C_ARG1) byv[LS.O[i]] = (uint16_t)i; else if (is_st(r)) byx[LS.X[i]] = (uint16_t)i; else if (LS.O[i] < MAXN) byo[r == C_TERN][LS.O[i]] = (uint16_t)i; }
    uint32_t last = 0, found = 0;
    for (uint32_t k = 0; k < nref; k += 1)
    {
        const RefH* h = &RH[k]; r_all += 1;
        const uint16_t i = h->r == C_V || h->r == C_ARG1 ? byv[h->o] : is_st(h->r) ? byx[h->x] : byo[h->r == C_TERN][h->o];
        if (i == 0xffff || (LS.R[i] != h->r)) { r_missing += 1; if (shown < 30 && dbg < 3) { dbg += 1; const uint32_t s2 = p1_stream(K, TD, PD, dbg_n, bufC[0] + PAD, bufI[0] + PAD); const uint8_t* C = bufC[0] + PAD; const uint16_t* I = bufI[0] + PAD; fprintf(stderr, "tok %u win %u stream:", h->o, h->o & 63); for (uint32_t z = 0; z < s2; z += 1) { const uint32_t tk = C[z] == C_V ? vtok[I[z]] : I[z]; if (tk + 8 > h->o && tk < h->o + 12) fprintf(stderr, " %s@%u", cname[C[z]], tk); } fprintf(stderr, "\n"); } if (shown < 30) { shown += 1; const uint32_t a = h->r == C_V || h->r == C_ARG1 ? vtok[h->o] : h->o; for (uint32_t z = 0; z < LS.n; z += 1) if (LS.F[z] >= h->f && LS.F[z] <= h->f + 3 && is_st(LS.R[z])) fprintf(stderr, "[%s o %u x %u f %u / x %u f %u] ", cname[LS.R[z]], LS.O[z], LS.X[z], LS.F[z], h->x, h->f); fprintf(stderr, "missing %s (has %s) at:", cname[h->r], i == 0xffff ? "-" : cname[LS.R[i] & 63]); for (uint32_t q = a > 6 ? a - 6 : 0; q < a + 14; q += 1) fprintf(stderr, " %s%u%s", q == a ? ">" : "", K[q], GETB(dropb, q) ? "x" : ""); fprintf(stderr, "\n"); } continue; }
        found += 1;
        if ((h->x != 0xffff && LS.X[i] != h->x) || LS.F[i] != h->f) { r_field += 1; if (shown < 30) { shown += 1; fprintf(stderr, "field %s o %u x %u/%u f %u/%u:", cname[h->r], h->o, LS.X[i], h->x, LS.F[i], h->f); for (uint32_t q = h->f > 6 ? h->f - 6u : 0; q < h->f + 14u; q += 1) fprintf(stderr, " %s%u%s", q == h->f ? ">" : "", K[q], GETB(dropb, q) ? "x" : ""); fprintf(stderr, "\n"); } }
        if (rowi[i] <= last) { r_order += 1; if (shown < 30) { shown += 1; fprintf(stderr, "order %s o %u row %u after %u f %u\n", cname[h->r], h->o, rowi[i], last, h->f); } }
        last = rowi[i];
    }
    r_extra += LS.n - found;
}
static void ref_compare(void)
{
    ref_cmp();
    const uint8_t* C = bufC[rounds_n & 1] + PAD;
    for (uint32_t i = 0; i < lastn;)
    {
        uint32_t j = i; char buf[96]; uint32_t o = 0; buf[0] = 0;
        while (j < lastn && (j == i || !(C[j] == C_SEP || C[j] == C_COND || C[j] == C_RET || C[j] == C_INITC))) { if (o < 80) { const uint16_t* I = bufI[rounds_n & 1] + PAD; const uint32_t tk = C[j] == C_V ? vtok[I[j]] : I[j]; if (C[j] == C_V || C[j] == C_BAD) o += (uint32_t)snprintf(buf + o, 96 - o, "%s%u ", cname[C[j] & 63], K[tk]); else o += (uint32_t)snprintf(buf + o, 96 - o, "%s ", cname[C[j] & 63]); } j += 1; }
        if (j - i > 1) { uint32_t k = 0; while (k < npats && strcmp(pats[k].s, buf) != 0) k++; if (k == npats && npats < 20000) { strcpy(pats[npats++].s, buf); } if (k < 20000) { pats[k].n += 1; pats[k].t += j - i; } }
        i = j;
    }
}
static int cmpp(const void* a, const void* b) { return (int)((const Pat*)b)->t - (int)((const Pat*)a)->t; }
static void ref_report(void)
{
    qsort(pats, npats, sizeof(Pat), cmpp);
    uint64_t t = 0; for (uint32_t i = 0; i < npats; i++) t += pats[i].t;
    printf("reference: %lu handles, %lu missing, %lu with another field, %lu out of order, %lu extra; %lu statements (%lu tokens) the reference itself cannot read\n", r_all, r_missing, r_field, r_order, r_extra, r_err, r_skipped);
    printf("marks: %lu declarations, %lu compound literals, %lu initializers, %lu sizeof, %lu left to the fallback\n", n_decl / 3, n_temp / 3, n_init / 3, n_sizeof / 3, n_bad / 3);
    printf("left: %lu tokens in %u patterns\n", t, npats);
    for (uint32_t i = 0; i < npats && i < 28; i++) printf("  %5u x %s\n", pats[i].n, pats[i].s);
}
