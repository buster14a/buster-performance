// Classes, tables, stream and rounds (from pipe.c), with dense value numbers.
#pragma once
enum { C_SEP = 0, C_V, C_LP, C_CP, C_LBK, C_RP, C_RBK, C_COMMA, C_COLON, C_QUES, C_DOT, C_ARROW, C_COND, C_RET, C_ARG1, C_BAD,
       C_BIN = 16 /* + kind - 32 */, C_LOR = C_BIN + 11, C_LAND, C_BOR, C_MINUSB = C_BIN + 25, C_PCT = C_BIN + 28, C_TERN,
       C_PRE, C_NOT = C_PRE, C_BNOT, C_NEG, C_POS, C_DEREF, C_ADDR, C_CAST, C_INCP, C_DECP, C_SIZEOF, C_PINC, C_PDEC, C_OPENI, C_CLOSE, C_INITC };
enum { H_BIN = 1, H_PRE = 2, H_POST = 4, H_GROUP = 8, H_SS = 16, H_TERN1 = 32, H_STMT = 64, H_DROP = 128 };
#ifdef V3
enum { G_BIN = 0, G_ASG, G_MEM, G_PRE, G_IDX, G_ARG, G_CALL, G_COND, G_LEAF, G_STEP, G_CAS, G_OTHER, G_N };
enum { C_XTRA = C_RP, C_LANDV = C_RBK, C_LORV = C_COLON /* no handle has these */, C_LEAFH = 61, C_ARGE, C_ARGN };
static uint8_t tabLast[128] __attribute__((aligned(64)));
#else
enum { G_BIN = 0, G_ASG, G_MEM, G_PRE, G_IDX, G_ARG, G_CALL, G_COND, G_OTHER, G_N };
#endif
#define MAXN 65536
#define PAD 128
#define T64 __attribute__((aligned(64)))
static uint8_t tabC[128] T64, tabC2[128] T64, tabQ1[128] T64, tabQ2[128] T64, tabRB[64] T64, tabLB[64] T64, tabM1[64] T64, tab0[64] T64, tabP1[64] T64, tabP2[64] T64, tabG[64] T64, tabIdx[64] T64;
static uint8_t ty_of_kind[256];
enum { Q1_ID = 1, Q1_DA = 2, Q1_TYK = 4, Q1_TAG = 8, Q1_STAR = 16, Q1_LIT = 32, Q1_INC = 64, Q1_CTRL = 128 };
enum { Q2_LP = 1, Q2_RP = 2, Q2_MAYUN = 4, Q2_SIZEOF = 8, Q2_SEP = 16, Q2_COLON = 32 };
static void tables(void)
{
    memset(tabC, C_BAD, 128);
    for (int i = 1; i <= 7; i += 1) tabC[i] = C_V;
    tabC[16] = C_LP; tabC[17] = C_RP; tabC[18] = tabC[19] = C_SEP; tabC[20] = C_LBK; tabC[21] = C_RBK; tabC[22] = C_SEP; tabC[23] = C_COMMA;
    tabC[24] = C_COLON; tabC[25] = C_QUES; tabC[26] = C_DOT; tabC[27] = C_ARROW; tabC[28] = C_BNOT;
    for (int i = 32; i <= 60; i += 1) tabC[i] = (uint8_t)(C_BIN + i - 32);
    tabC[61] = C_NOT; tabC[62] = C_DECP; tabC[63] = C_INCP; tabC[93] = tabC[100] = C_SIZEOF;
    for (int i = 82; i <= 94; i += 1) if (i != 93) tabC[i] = C_SEP;
    tabC[82] = C_RET;
    memcpy(tabC2, tabC, 128);
    tabC2[56] = C_POS; tabC2[57] = C_NEG; tabC2[58] = C_DEREF; tabC2[47] = C_ADDR; tabC2[62] = C_PDEC; tabC2[63] = C_PINC; tabC2[17] = C_CAST; tabC2[16] = C_CP;
    tabQ1[1] = Q1_ID; tabQ1[26] = tabQ1[27] = Q1_DA; tabQ1[58] = Q1_STAR;
    for (int i = 2; i <= 7; i += 1) tabQ1[i] = Q1_LIT;
    tabQ1[21] = Q1_LIT;
    for (int i = 64; i <= 81; i += 1) tabQ1[i] = Q1_TYK;
    tabQ1[95] = tabQ1[96] = tabQ1[97] = tabQ1[98] = tabQ1[99] = tabQ1[106] = tabQ1[107] = Q1_TYK;
    tabQ1[72] = tabQ1[73] = tabQ1[74] = Q1_TYK | Q1_TAG;
    tabQ1[62] = tabQ1[63] = Q1_INC;
    tabQ1[83] = tabQ1[85] = tabQ1[86] = tabQ1[90] = Q1_CTRL;
    for (int i = 0; i < 128; i += 1) ty_of_kind[i] = (tabQ1[i] & Q1_TYK) != 0;
    tabQ2[16] = Q2_LP; tabQ2[17] = Q2_RP; tabQ2[56] = tabQ2[57] = tabQ2[58] = tabQ2[47] = Q2_MAYUN; tabQ2[93] = tabQ2[100] = Q2_SIZEOF;
    for (int i = 0; i < 128; i += 1) if (tabC[i] == C_SEP || tabC[i] == C_RET) tabQ2[i] = Q2_SEP;
    tabQ2[24] = Q2_COLON;
    static const uint8_t lev[29] = { 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 22, 24, 26, 28, 30, 32, 32, 34, 34, 34, 34, 36, 36, 38, 38, 40, 40, 40 };
    for (int i = 0; i < 64; i += 1) { tabLB[i] = 2; tabRB[i] = 0; tabM1[i] = H_PRE | H_GROUP | H_TERN1 | H_STMT | H_DROP | H_SS; tabP1[i] = H_POST; tabP2[i] = H_BIN | H_PRE | H_POST | H_SS; tabG[i] = G_OTHER; }
    for (int i = 0; i < 29; i += 1) { tabLB[C_BIN + i] = lev[i]; tabRB[C_BIN + i] = i < 11 ? 17 : lev[i]; tab0[C_BIN + i] = H_BIN; }
    tabLB[C_TERN] = 20; tabRB[C_TERN] = 19; tab0[C_TERN] = H_BIN; tabLB[C_QUES] = 20; tabLB[C_COMMA] = tabRB[C_COMMA] = 10; tabLB[C_BAD] = 63;
    for (int i = C_PRE; i <= C_SIZEOF; i += 1) { tabRB[i] = 50; tab0[i] = H_PRE; tabG[i] = G_PRE; }
    const uint8_t post[] = { C_DOT, C_ARROW, C_PINC, C_PDEC };
    for (int i = 0; i < 4; i += 1) { tabLB[post[i]] = 60; tab0[post[i]] = H_POST; }
    tabLB[C_CP] = tabLB[C_LBK] = 60;
    tabM1[C_V] = (uint8_t)~H_SS;
    tab0[C_LP] = H_GROUP | H_DROP; tab0[C_LBK] = H_GROUP; tab0[C_QUES] = H_TERN1 | H_DROP; tab0[C_SEP] = tab0[C_COND] = tab0[C_RET] = H_STMT | H_DROP | H_SS;
tab0[C_OPENI] = H_STMT; tabLB[C_OPENI] = 63; tabP2[C_OPENI] = H_SS; tab0[C_INITC] = H_STMT | H_DROP | H_SS; tabP2[C_INITC] |= H_STMT; tabP2[C_CLOSE] |= H_STMT; tabP1[C_INITC] |= H_SS; tabP1[C_CLOSE] |= H_SS;
    for (int i = 0; i < 64; i += 1) if (i != C_SEP && i != C_COND && i != C_RET && i != C_INITC && i != C_OPENI) tabM1[i] &= (uint8_t)~H_SS;
    tabP1[C_V] = (uint8_t)~H_SS; tabP1[C_SEP] |= H_SS; tabP1[C_COND] |= H_SS; tabP1[C_RET] |= H_SS;
    tabP2[C_RP] |= H_GROUP; tabP2[C_RBK] |= H_GROUP; tabP2[C_COLON] |= H_TERN1; tabP2[C_COMMA] |= H_DROP; tabP2[C_SEP] |= H_STMT; tabP2[C_COND] |= H_STMT; tabP2[C_RET] |= H_STMT;
    for (int c = C_BOR; c <= C_PCT; c += 1) tabG[c] = G_BIN;
    tabG[C_BIN] = G_ASG; tabG[C_DOT] = tabG[C_ARROW] = G_MEM; tabG[C_LBK] = G_IDX; tabG[C_V] = tabG[C_ARG1] = G_ARG; tabG[C_CP] = G_CALL; tabG[C_COND] = tabG[C_RET] = G_COND; tabG[C_LOR] = tabG[C_LAND] = G_COND;
    tabG[C_SEP] = 15; tabG[C_LP] = 15;
    for (int c = C_BOR; c <= C_PCT; c += 1) tabIdx[c] = (uint8_t)(c - C_BOR < 14 ? c - C_BOR : 15);
    kt_pre[C_CAST] = 0x40; kt_pre[C_ADDR] = 0x80; kt_pre[C_DEREF] = 0x20; kt_pre[C_NEG] = kt_pre[C_BNOT] = 0x10; kt_pre[C_NOT] = 0x18;
#ifdef V3
    kt_pre[C_NEG] = 0x11; tabG[C_LEAFH] = G_LEAF; tabG[C_ARGE] = G_ARG; tabG[C_ARGN] = 15; tabG[C_INCP] = tabG[C_DECP] = tabG[C_PINC] = tabG[C_PDEC] = G_STEP; for (int c = 1; c <= 10; c += 1) tabG[C_BIN + c] = G_CAS;
    memset(tabLast, 0xff, 128); tabLast[22] = 0; tabLast[21] = 0; for (int i = 45; i <= 60; i += 1) tabLast[i] = 0xfe;
#endif
}
typedef struct { uint8_t R[MAXN + PAD], E[MAXN + PAD]; uint16_t L[MAXN + PAD], O[MAXN + PAD], X[MAXN + PAD], F[MAXN + PAD]; uint32_t n; } Lists;
static uint8_t bufC[2][MAXN + 2 * PAD] T64; static uint16_t bufI[2][MAXN + 2 * PAD] T64;
static uint8_t K[MAXN + 2 * PAD], TD[MAXN + 2 * PAD], PD[MAXN + 2 * PAD]; static uint32_t D[MAXN + 2 * PAD]; static uint64_t val0[MAXN + 2 * PAD];
static uint64_t* const val = val0; // entry 0 is spare
static uint16_t vtok[MAXN + PAD]; // the token of each value
static uint64_t binb[MAXN / 64 + 4], preb[MAXN / 64 + 4]; static uint32_t nval;
static uint16_t iota16[32] T64; static Lists LS, GL[G_N];
static uint16_t ge[64][G_N]; // where each kind's list ends after each round
static uint16_t gr[64]; static uint32_t rounds_n;

// What the declaration pass knows about a body before its expressions are read: marks, by plain C. DROPB: not part of an expression. SEPB: separates initializer elements or declarators.
// OPENB and CLOSEB: the braces of a compound literal. VALB: a value although its kind is a keyword. BADB: left to the fallback.
static uint64_t forlp[MAXN / 64 + 4], forco[MAXN / 64 + 4]; static uint16_t fors[MAXN / 4 + PAD][2]; static uint32_t nfors; // the heads of for loops (pipe4.c, heads_for): the first experiment took the first expression for the condition
static uint64_t sepb[MAXN / 64 + 4], dropb[MAXN / 64 + 4], openb[MAXN / 64 + 4], closeb[MAXN / 64 + 4], valb[MAXN / 64 + 4], badb[MAXN / 64 + 4];
static uint64_t n_decl, n_temp, n_init, n_bad, n_sizeof, n_deep;
#define SETB(m, i) ((m)[(i) >> 6] |= 1ull << ((i) & 63))
#define GETB(m, i) (((m)[(i) >> 6] >> ((i) & 63)) & 1)
typedef struct { const uint8_t *k, *td; uint32_t n; } P0;
static uint32_t p0_match(const P0* p, uint32_t i) { uint32_t d = 0; for (; i < p->n; i += 1) { const uint8_t c = p->k[i]; d += c == 16 || c == 18 || c == 20; d -= c == 17 || c == 19 || c == 21; if (d == 0) return i; } return p->n - 1; }
static void p0_drop(uint32_t a, uint32_t b) { for (; a < b; a += 1) SETB(dropb, a); }
static bool p0_type(const P0* p, uint32_t i) { const uint8_t c = p->k[i]; return ty_of_kind[c] || p->td[i] || c == 111 || c == 98 || c == 109 || c == 110; }
static uint32_t p0_init(const P0* p, uint32_t i, bool temp);
// One token inside an expression; gives the next one.
static uint32_t p0_expr(const P0* p, uint32_t i)
{
    const uint8_t c = p->k[i];
    if (c == 103 || c == 105) { const uint32_t e = p0_match(p, i + 1); p0_drop(i, e + 1); return e + 1; }
    if (c == 104) { SETB(dropb, i); return i + 1; }
    if ((c == 93 || c == 100) && !(p->k[i + 1] == 16 && p0_type(p, i + 2)))
    {
        uint32_t e = i + 1;
        while (p->k[e] == 58 || p->k[e] == 47 || p->k[e] == 57 || p->k[e] == 61 || p->k[e] == 28) e += 1;
        e = p->k[e] == 16 ? p0_match(p, e) + 1 : e + 1;
        for (;;) { if (p->k[e] == 20 || (p->k[e] == 16)) e = p0_match(p, e) + 1; else if (p->k[e] == 26 || p->k[e] == 27) e += 2; else break; }
        SETB(valb, i); p0_drop(i + 1, e); n_sizeof += 1;
        return e;
    }
    if (c == 116) { const uint32_t e = p0_match(p, i + 1); SETB(valb, i); p0_drop(i + 1, e + 1); return e + 1; }
    if (c == 113) { const uint32_t e = p0_match(p, i + 1); uint32_t t = e, d = 0; SETB(valb, i); while (t > i + 2) { t -= 1; d += p->k[t] == 17; d -= p->k[t] == 16; if (d == 0 && p->k[t] == 23) break; } p0_drop(t, e); return i + 2; }
    if (c == 101) { const uint32_t e = p0_match(p, i + 1); SETB(badb, i); SETB(valb, i); p0_drop(i + 1, e + 1); n_bad += 1; return e + 1; }
    if (c >= 112 && c < 128) { SETB(valb, i); return i + 1; }
    if (c >= 128) { SETB(valb, i); return i + 1; }
    if (c == 3 && p->k[i + 1] == 3) { SETB(dropb, i); return i + 1; }
    if (c == 16 && p->k[i + 1] == 18) { const uint32_t e = p0_match(p, i); SETB(badb, i); SETB(valb, i); p0_drop(i + 1, e + 1); n_bad += 1; return e + 1; }
#ifdef SHOWI
    if (c == 18) { static int q; if (q++ < 12) { for (uint32_t z = i - 24; z < i + 6; z += 1) fprintf(stderr, " %s%u", z == i ? ">" : "", p->k[z]); fprintf(stderr, "\n"); } }
#endif
    if (c == 18) return p0_init(p, i, true);
    if (c == 16 && p0_type(p, i + 1)) { const uint32_t e = p0_match(p, i); bool deep = false; for (uint32_t j = i + 1; j < e; j += 1) deep |= p->k[j] == 16 || p->k[j] == 20; if (deep) { p0_drop(i + 2, e); n_deep += 1; } if (p->k[e + 1] == 18) return p0_init(p, e + 1, true); if (deep) return e + 1; }
    return i + 1;
}
static uint32_t p0_init(const P0* p, uint32_t i, bool temp)
{
    uint32_t d = 0, pd = 0, desig = 1;
    if (temp) n_temp += 1; else n_init += 1;
    if (p->k[i + 1] == 19) { SETB(dropb, i); SETB(dropb, i + 1); return i + 2; }
    SETB(openb, i);
    i += 1;
    while (i < p->n)
    {
        const uint8_t c = p->k[i];
        if (pd == 0 && c == 23) { if (p->k[i + 1] == 19) SETB(dropb, i); else SETB(sepb, i); desig = 1; i += 1; continue; }
        if (pd == 0 && c == 19) { if (d == 0) { SETB(closeb, i); return i + 1; } SETB(dropb, i); d -= 1; i += 1; continue; }
        if (desig && c == 18) { SETB(dropb, i); d += 1; i += 1; if (p->k[i] == 19) { } continue; }
        if (desig && c == 26) { SETB(dropb, i); SETB(dropb, i + 1); i += 2; continue; }
        if (desig && c == 20) { const uint32_t e = p0_match(p, i); p0_drop(i, e + 1); i = e + 1; continue; }
        if (desig && c == 32) { SETB(dropb, i); i += 1; continue; }
        desig = 0;
        const uint32_t to = p0_expr(p, i);
        if (to == i + 1) { pd += c == 16 || c == 20; pd -= c == 17 || c == 21; }
        i = to;
    }
    return i;
}
static uint32_t p0_declarators(const P0* p, uint32_t i)
{
    for (;;)
    {
        while (p->k[i] == 58 || p->k[i] == 78 || p->k[i] == 79 || p->k[i] == 81 || p->k[i] == 103 || p->k[i] == 104) { if (p->k[i] == 103) { const uint32_t e = p0_match(p, i + 1); p0_drop(i, e + 1); i = e + 1; } else { SETB(dropb, i); i += 1; } }
        if (p->k[i] == 16) { const uint32_t e = p0_match(p, i); uint32_t nm = i; while (nm < e && p->k[nm] != 1) nm += 1; for (uint32_t j = i; j <= e; j += 1) if (j != nm) SETB(dropb, j); i = e + 1; }
        else if (p->k[i] == 1) i += 1;
        while (p->k[i] == 20 || p->k[i] == 16 || p->k[i] == 103 || p->k[i] == 105) { const uint32_t e = p0_match(p, i + (p->k[i] > 100)); p0_drop(i, e + 1); i = e + 1; }
        if (p->k[i] == 32)
        {
            uint32_t pd = 0;
            if (p->k[i + 1] == 18) { SETB(dropb, i); i = p0_init(p, i + 1, false); }
            else { i += 1; while (i < p->n && !(pd == 0 && (p->k[i] == 23 || p->k[i] == 22))) { const uint8_t c = p->k[i]; const uint32_t to = p0_expr(p, i); if (to == i + 1) { pd += c == 16 || c == 20; pd -= c == 17 || c == 21; } i = to; } }
        }
        if (p->k[i] == 23) { SETB(sepb, i); i += 1; continue; }
        return i;
    }
}
// The plain walk over statements, from token i, where one starts, to the end of the statement that holds token `stop`.
static __attribute__((noinline)) uint32_t p0_walk(const P0* p, uint32_t i, uint32_t stop)
{
    const uint8_t *const k = p->k, *const td = p->td; const uint32_t n = p->n;
    uint8_t st[256]; uint32_t d = 0;
    bool start = true;
    while (i < n && (i <= stop || !start))
    {
        const uint8_t c = k[i];
        if (start && c == 75) { uint32_t dd = 0, e = i; while (e < n && !(dd == 0 && k[e] == 22)) { dd += k[e] == 18; dd -= k[e] == 19; e += 1; } p0_drop(i, e); i = e; start = false; continue; }
        if (start && c == 1 && k[i + 1] == 24) { SETB(dropb, i); SETB(dropb, i + 1); i += 2; continue; } // a label
        if (start && c == 105) { uint32_t e = i; while (e < n && k[e] != 22) e += 1; p0_drop(i, e); i = e; start = false; continue; }
        if (start && c == 94) { uint32_t e = i + 1; while (e < n && k[e] != 22) { if (k[e] == 1 && k[i + 1] != 58) SETB(dropb, e); e += 1; } i = k[i + 1] == 58 ? i + 1 : e; if (k[i] == 58) { start = false; SETB(dropb, i); i += 1; } start = false; continue; }
        if (start && p0_type(p, i) && !(p->td[i] && (k[i + 1] == 26 || k[i + 1] == 27 || (k[i + 1] >= 32 && k[i + 1] <= 42) || k[i + 1] == 16)))
        {
            n_decl += 1;
            bool seen = false;
            while (i < n)
            {
                const uint8_t q = k[i];
                if (q >= 72 && q <= 74) { SETB(dropb, i); i += 1; if (k[i] == 103) { const uint32_t e = p0_match(p, i + 1); p0_drop(i, e + 1); i = e + 1; } if (k[i] == 1) { SETB(dropb, i); i += 1; } if (k[i] == 18) { const uint32_t e = p0_match(p, i); p0_drop(i, e + 1); i = e + 1; } seen = true; }
                else if (q == 111 || q == 103 || q == 110) { const uint32_t e = p0_match(p, i + 1); p0_drop(i, e + 1); i = e + 1; seen |= q == 111; }
                else if (ty_of_kind[q] || q == 98 || q == 109 || q == 104) { SETB(dropb, i); i += 1; seen |= (q >= 65 && q <= 71) || (q >= 95 && q <= 97); }
                else if (q == 1 && td[i] && !seen) { SETB(dropb, i); i += 1; seen = true; }
                else break;
            }
            i = p0_declarators(p, i);
            start = false;
            continue;
        }
        start = false;
        if (c == 22) { start = d == 0 || st[d - 1] != 2; i += 1; continue; }
        if (c == 18 || c == 19) { start = true; i += 1; continue; }
        if (c == 84 || c == 87) { start = true; i += 1; continue; }
        if (c == 92) { SETB(dropb, i + 1); start = true; i += 2; continue; }
        if (c == 91) { uint32_t pd = 0, q = 0; i += 1; while (i < n && !(pd == 0 && q == 0 && k[i] == 24)) { const uint8_t g = k[i]; const uint32_t to = p0_expr(p, i); q += g == 25; q -= g == 24 && q != 0; if (to == i + 1) { pd += g == 16; pd -= g == 17; } i = to; } SETB(sepb, i); i += 1; start = true; continue; }
        if (c == 16) { const uint8_t b = i != 0 ? k[i - 1] : 0; if (b != 83 && b != 85 && b != 86 && b != 90 && (k[i + 1] == 18 || p0_type(p, i + 1))) { const uint32_t to = p0_expr(p, i); if (to != i + 1) { i = to; continue; } } if (k[i + 1] == 18) { i = p0_expr(p, i); continue; } st[d] = b == 83 || b == 85 || b == 90 ? 1 : b == 86 ? 2 : 0; d += d < 255; start = b == 86; i += 1; continue; }
        if (c == 17) { d -= d != 0; start = st[d] != 0; i += 1; if (start && k[i] == 22) start = true; continue; }
        i = p0_expr(p, i);
    }
    return i < n ? i : n;
}
static __attribute__((noinline)) void p0_marks(const uint8_t* k, const uint8_t* td, uint32_t n)
{
    const P0 P = { k, td, n };
    for (uint32_t b = 0; b <= (n >> 6) + 1; b += 1) sepb[b] = dropb[b] = openb[b] = closeb[b] = valb[b] = badb[b] = 0;
    p0_walk(&P, 0, n);
}
static uint64_t stayb[MAXN / 64 + 4];
#ifdef DECLS
static uint8_t tabThru[128] T64, iota8d[64] T64; static uint16_t dposS[MAXN + PAD], dapS[MAXN + PAD], dstS[MAXN + PAD]; static uint64_t datb[MAXN / 64 + 4]; static uint32_t dndS, dnaS, dnsS;
static inline __attribute__((always_inline)) uint32_t dput(uint16_t* d, uint32_t n, uint64_t m, uint32_t b) { _mm512_storeu_si512(d + n, _mm512_add_epi16(_mm512_set1_epi16((short)b), _mm512_cvtepu8_epi16(_mm512_castsi512_si256(_mm512_maskz_compress_epi8(m, _mm512_load_si512(iota8d)))))); return n + (uint32_t)_mm_popcnt_u64(m); }
#endif
static __attribute__((noinline)) uint32_t p1_stream(const uint8_t* restrict k, const uint8_t* restrict td, const uint8_t* restrict pd, uint32_t n, uint8_t* restrict C, uint16_t* restrict I)
{
    const __m512i ca = _mm512_load_si512(tabC), cb = _mm512_load_si512(tabC + 64), da_ = _mm512_load_si512(tabC2), db_ = _mm512_load_si512(tabC2 + 64);
    const __m512i q1a = _mm512_load_si512(tabQ1), q1b = _mm512_load_si512(tabQ1 + 64), q2a = _mm512_load_si512(tabQ2), q2b = _mm512_load_si512(tabQ2 + 64);
    __m512i i0 = _mm512_load_si512(iota16);
    uint64_t c_da = 0, c_tag = 0, c_lp = 0, c_sz = 0, c_ve = 0, c_ctrl = 0, c_run = 0, c_sep = 0, c_sepk = 0;
#ifdef DECLS
    uint64_t c_st = 1, c_ct = 0, c_su = 0, c_tg = 0; uint32_t dnd = 0, dna = 0, dns = 0;
#endif
    unsigned char a0 = 0, a1 = 0, a2 = 0; uint64_t c_lc = 0; stayb[0] = 0;
    uint64_t open0 = 0, openctl = 0;
    uint32_t o = 1, oi = 1, nv = 1;
    C[0] = C_SEP; I[0] = 0xffff;
    __m512i vi = _mm512_add_epi16(_mm512_load_si512(iota16), _mm512_set1_epi16(1));
    for (uint32_t b = 0; b < n; b += 64)
    {
        const __m512i kv = _mm512_loadu_si512(k + b);
        const __m512i q1 = _mm512_permutex2var_epi8(q1a, kv, q1b), q2 = _mm512_permutex2var_epi8(q2a, kv, q2b);
#define T1(x) ((uint64_t)_mm512_test_epi8_mask(q1, _mm512_set1_epi8((char)(x))))
#define T2(x) ((uint64_t)_mm512_test_epi8_mask(q2, _mm512_set1_epi8((char)(x))))
        const uint64_t id = T1(Q1_ID), da = T1(Q1_DA), tyk = T1(Q1_TYK), tag = T1(Q1_TAG), star = T1(Q1_STAR), lit = T1(Q1_LIT), inc = T1(Q1_INC), ctrl = T1(Q1_CTRL);
        const uint64_t lp = T2(Q2_LP), rp = T2(Q2_RP), may = T2(Q2_MAYUN), sz = T2(Q2_SIZEOF), sep0 = T2(Q2_SEP);
        const __m512i tdv = _mm512_loadu_si512(td + b), pdv = _mm512_loadu_si512(pd + b);
        const uint64_t tdm = _mm512_test_epi8_mask(tdv, tdv);
        const uint64_t pd1 = _mm512_cmpeq_epi8_mask(pdv, _mm512_set1_epi8(1)), pd0 = _mm512_testn_epi8_mask(pdv, pdv);
        const uint64_t memn = id & ((da << 1) | c_da);
        c_da = da >> 63;
        const uint64_t ty = tyk | (id & ((tag << 1) | c_tag)) | (tdm & ~memn);
        c_tag = tag >> 63;
        const uint64_t drp = dropb[b >> 6], run = ty | star | drp, starts = ty & ~((run << 1) | c_run), plp = (lp << 1) | c_lp;
        c_run = run >> 63;
        c_lp = lp >> 63;
        unsigned long long t0, t1, t2;
        a0 = _addcarry_u64(a0, run, starts, &t0);
        a1 = _addcarry_u64(a1, run, starts & plp, &t1);
        a2 = _addcarry_u64(a2, run, starts & ((sz << 2) | c_sz) & plp, &t2);
        c_sz = sz >> 62;
        const uint64_t typed = run & ~t0, szv = t2 & ~run & rp, casts = t1 & ~run & rp & ~szv;
        const uint64_t lptyped = lp & ((starts >> 1) | ((uint64_t)(ty_of_kind[k[b + 64]] | td[b + 64]) << 63));
        const uint64_t ctl = lp & ((ctrl << 1) | c_ctrl);
        c_ctrl = ctrl >> 63;
        const uint64_t lp0 = lp & pd1, rp0 = rp & pd0, flags = (_pext_u64(ctl, lp0) << open0) | openctl, ctr = _pdep_u64(flags, rp0), nrp = (uint64_t)_mm_popcnt_u64(rp0);
        open0 += (uint64_t)_mm_popcnt_u64(lp0) - nrp;
        openctl = (flags >> (nrp & 63)) & open0;
        const uint64_t vlb = valb[b >> 6], ve = (id & ~typed) | lit | (rp & ~(casts | ctr)) | vlb;
        uint64_t pve = (ve << 1) | c_ve;
        c_ve = ve >> 63;
        const uint64_t postinc = inc & pve;
        pve |= postinc << 1;
        CTRB(b >> 6, ctr);
#ifdef DECLS // part 2: where declarations start, and the names behind a prefix & whose own address it is
        {
            const uint64_t stp = sep0 & pd0, at = starts & ((stp << 1) | c_st | (ctl << 1) | c_ct);
            const __m512i k2 = _mm512_permutex2var_epi8(_mm512_load_si512(tabThru), _mm512_loadu_si512(k + b + 2), _mm512_load_si512(tabThru + 64));
            const uint64_t am = _mm512_mask_cmpeq_epi8_mask(may & ~pve, kv, _mm512_set1_epi8(47)) & _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(k + b + 1), _mm512_set1_epi8(1)) & ~_mm512_test_epi8_mask(k2, k2);
            c_st = stp >> 63; c_ct = ctl >> 63; datb[b >> 6] = at;
            dnd = dput(dposS, dnd, at, b); dna = dput(dapS, dna, am, b);
            // `{` behind struct or union and maybe a tag
            const uint64_t su = _mm512_cmpeq_epi8_mask(_mm512_or_si512(kv, _mm512_set1_epi8(1)), _mm512_set1_epi8(73)), s1 = su << 1 | c_su, tg = s1 & _mm512_cmpeq_epi8_mask(kv, _mm512_set1_epi8(1)), body = (s1 | tg << 1 | c_tg) & _mm512_cmpeq_epi8_mask(kv, _mm512_set1_epi8(18));
            c_su = su >> 63; c_tg = tg >> 63; if (__builtin_expect(body != 0, 0)) dns = dput(dstS, dns, body, b);
        }
#endif
        const uint64_t dcol = T2(Q2_COLON) & ((sep0 << 1) | c_sep); // the colon of `default`
        c_sep = sep0 >> 63;
        const uint64_t ini = sepb[b >> 6], opn = openb[b >> 6], cls = closeb[b >> 6], tmp = casts & ((opn >> 1) | (openb[(b >> 6) + 1] << 63));
        const uint64_t sep = sep0 | ctl | ctr | dcol | ini;
        const uint64_t sepk = _bzhi_u64(sep & ~(drp | opn | cls), n - b < 64 ? n - b : 64), dup = sepk & (sepk >> 1), dupi = sepk & ((sepk << 1) | c_sepk); // of a row of separators the class of the last one stays, which says what its value is for, and the token of the first
        o -= (uint32_t)(sepk & c_sepk); // the row goes on from the last vector: its class is written again
        c_sepk = sepk >> 63;
        __m512i c = _mm512_permutex2var_epi8(ca, kv, cb);
        c = _mm512_mask_mov_epi8(c, (may & ~pve) | casts | postinc | (lp & pve), _mm512_permutex2var_epi8(da_, kv, db_));
        c = _mm512_mask_mov_epi8(c, szv, _mm512_set1_epi8(C_V));
        c = _mm512_mask_mov_epi8(c, ctl, _mm512_set1_epi8(C_COND));
        c = _mm512_mask_mov_epi8(c, ctr | dcol | forlp[b >> 6], _mm512_setzero_si512());
        c = _mm512_mask_mov_epi8(c, forco[b >> 6], _mm512_set1_epi8(C_COND)); // a for's condition stands behind its first `;`
        c = _mm512_mask_mov_epi8(c, tmp | vlb, _mm512_set1_epi8(C_V));
        c = _mm512_mask_mov_epi8(c, ini, _mm512_set1_epi8(C_INITC));
        c = _mm512_mask_mov_epi8(c, opn, _mm512_set1_epi8(C_OPENI));
        c = _mm512_mask_mov_epi8(c, cls, _mm512_set1_epi8(C_CLOSE));
        const uint64_t keep0 = ~(typed | memn | (lptyped & ~ctl) | drp) & _bzhi_u64(~0ull, n - b < 64 ? n - b : 64), keep = keep0 & ~dup, keepi = keep0 & ~dupi;
        const __m512i i1 = _mm512_add_epi16(i0, _mm512_set1_epi16(32));
        const uint32_t h = (uint32_t)_mm_popcnt_u32((uint32_t)keepi);
        // A value's entry holds its number, every other one its token.
        const uint64_t vm = _mm512_mask_cmpeq_epi8_mask(keep, c, _mm512_set1_epi8(C_V)), nv0 = (uint64_t)_mm_popcnt_u32((uint32_t)vm);
        const __m512i j0 = _mm512_mask_expand_epi16(i0, (__mmask32)vm, vi), j1 = _mm512_mask_expand_epi16(i1, (__mmask32)(vm >> 32), _mm512_add_epi16(vi, _mm512_set1_epi16((short)nv0)));
        const uint64_t nvw = (uint64_t)_mm_popcnt_u64(vm);
        _mm512_storeu_si512(vtok + nv, _mm512_maskz_compress_epi16((__mmask32)vm, i0));
        _mm512_storeu_si512(vtok + nv + nv0, _mm512_maskz_compress_epi16((__mmask32)(vm >> 32), i1));
        nv += (uint32_t)nvw;
        vi = _mm512_add_epi16(vi, _mm512_set1_epi16((short)nvw));
        {
            // By the value's number: the name of a function that is called right there, a string that is an argument by itself.
            const __m512i kn = _mm512_loadu_si512(k + b + 1);
            const uint64_t com = _mm512_cmpeq_epi8_mask(kv, _mm512_set1_epi8(23)), strk = _mm512_cmpeq_epi8_mask(kv, _mm512_set1_epi8(3)), lc = lp | com;
            const uint64_t nlp = _mm512_cmpeq_epi8_mask(kn, _mm512_set1_epi8(16)), nend = _mm512_cmpeq_epi8_mask(kn, _mm512_set1_epi8(17)) | _mm512_cmpeq_epi8_mask(kn, _mm512_set1_epi8(23));
            const uint64_t sv = _pext_u64((id & nlp) | (strk & ((lc << 1) | c_lc) & nend), vm);
            const uint32_t nw = nv - (uint32_t)nvw, at = nw & 63;
            c_lc = lc >> 63;
            stayb[nw >> 6] |= sv << at;
            stayb[(nw >> 6) + 1] = (sv >> 1) >> (63 - at);
        }
        binb[b >> 6] = _mm512_mask_cmplt_epu8_mask(keep, _mm512_sub_epi8(c, _mm512_set1_epi8(C_BIN)), _mm512_set1_epi8(C_TERN - C_BIN));
#ifdef V3
        preb[b >> 6] = _mm512_mask_cmplt_epu8_mask(keep, _mm512_sub_epi8(c, _mm512_set1_epi8(C_PRE)), _mm512_set1_epi8(C_SIZEOF - C_PRE));
#endif
        _mm512_storeu_si512(C + o, _mm512_maskz_compress_epi8(keep, c));
        _mm512_storeu_si512(I + oi, _mm512_maskz_compress_epi16((__mmask32)keepi, j0));
        _mm512_storeu_si512(I + oi + h, _mm512_maskz_compress_epi16((__mmask32)(keepi >> 32), j1));
        oi += (uint32_t)_mm_popcnt_u64(keepi);
        i0 = _mm512_add_epi16(i1, _mm512_set1_epi16(32));
        o += (uint32_t)_mm_popcnt_u64(keep);
    }
    nval = nv;
#ifdef DECLS
    dndS = dnd; dnaS = dna; dnsS = dns;
#endif
    return o;
}
#define STRIDE 61
static uint8_t iota8s[64] T64; static __attribute__((constructor)) void iota8s_(void) { for (int i = 0; i < 64; i += 1) iota8s[i] = (uint8_t)i; }
static inline __attribute__((always_inline)) uint32_t p2_round(const uint8_t* restrict C, const uint16_t* restrict I, uint32_t n, uint64_t first, uint8_t* restrict C2, uint16_t* restrict I2, Lists* restrict S)
{
    const __m512i trb = _mm512_load_si512(tabRB), tlb = _mm512_load_si512(tabLB), m1 = _mm512_load_si512(tabM1), m0 = _mm512_load_si512(tab0), p1 = _mm512_load_si512(tabP1), p2 = _mm512_load_si512(tabP2);
    const __m512i ones = _mm512_set1_epi8(-1), nobin = _mm512_set1_epi8((char)~H_BIN), nobinpre = _mm512_set1_epi8((char)~(H_BIN | H_PRE));
    uint32_t o = 0, nh = S->n;
    uint64_t rem_in = first;
    for (uint32_t b = 0; b < n; b += STRIDE)
    {
        const __m512i c0 = _mm512_loadu_si512(C + b), cp2 = _mm512_loadu_si512(C + b + 2);
        const uint64_t emit = _bzhi_u64((1ull << STRIDE) - 1, n - b < 64 ? n - b : 64);
        const __mmask64 kl = _mm512_cmpge_epu8_mask(_mm512_permutexvar_epi8(_mm512_loadu_si512(C + b - 2), trb), _mm512_permutexvar_epi8(c0, tlb));
        const __mmask64 kr = _mm512_cmpge_epu8_mask(_mm512_permutexvar_epi8(c0, trb), _mm512_permutexvar_epi8(cp2, tlb));
        const __m512i pm = _mm512_permutexvar_epi8(_mm512_loadu_si512(C + b - 1), m1);
        __m512i r = _mm512_ternarylogic_epi64(pm, _mm512_permutexvar_epi8(c0, m0), _mm512_permutexvar_epi8(_mm512_loadu_si512(C + b + 1), p1), 0x80);
        r = _mm512_ternarylogic_epi64(r, _mm512_permutexvar_epi8(cp2, p2), _mm512_mask_mov_epi8(nobinpre, kr, ones), 0x80);
        r = _mm512_and_si512(r, _mm512_mask_mov_epi8(ones, kl, nobin));
        const uint64_t v = _mm512_cmpeq_epi8_mask(c0, _mm512_set1_epi8(C_V)), rn = v | _mm512_cmpeq_epi8_mask(c0, _mm512_set1_epi8(C_COMMA));
const uint64_t opn = _mm512_cmpeq_epi8_mask(c0, _mm512_set1_epi8(C_OPENI)), oc = emit & opn & (_mm512_cmpeq_epi8_mask(c0, _mm512_set1_epi8(C_CLOSE)) >> 1); // all elements are done
        const uint64_t cp = _mm512_cmpeq_epi8_mask(c0, _mm512_set1_epi8(C_CP)) & emit, rp = _mm512_cmpeq_epi8_mask(c0, _mm512_set1_epi8(C_RP));
        const uint64_t s0 = (cp << 1) & v, e_all = (rn + s0) & ~rn, rpw = _bzhi_u64(rp, STRIDE + 1), sok = _pdep_u64(_pext_u64(rpw, e_all), s0), eok = e_all & rpw, args = eok - sok;
        const uint64_t cpz = cp & (rp >> 1); // all arguments are done
        const uint64_t lbk = _mm512_cmpeq_epi8_mask(c0, _mm512_set1_epi8(C_LBK)), go = emit & ~(lbk & ~_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(C + b - 1), _mm512_set1_epi8(C_V))); // an index waits for the value before it
        const uint64_t ix = _mm512_mask_test_epi8_mask(lbk & go, r, _mm512_set1_epi8(H_GROUP));
        const uint64_t r0 = _mm512_test_epi8_mask(r, _mm512_set1_epi8(H_BIN | H_PRE | H_POST | H_GROUP | H_SS)) & go;
        // A finished statement takes its left separator along only if nothing before it still ends there.
        const uint64_t r0s = _mm512_mask_test_epi8_mask(_mm512_test_epi8_mask(pm, _mm512_set1_epi8(H_SS)), r, _mm512_set1_epi8(H_STMT)) & emit;
        const uint64_t r1 = (_mm512_test_epi8_mask(r, _mm512_set1_epi8((char)(H_BIN | H_TERN1 | H_STMT | H_DROP))) & emit) | ix;
        const uint64_t r2 = _mm512_test_epi8_mask(r, _mm512_set1_epi8((char)(H_GROUP | H_TERN1 | H_DROP))) & go;
        const __mmask64 tern = _mm512_test_epi8_mask(r, _mm512_set1_epi8(H_TERN1));
        const uint64_t hp = (_mm512_test_epi8_mask(r, _mm512_set1_epi8((char)~(H_GROUP | H_DROP | H_SS))) & emit) | ix;
        const uint64_t rem = r0 | r0s | oc | (oc << 1) | (r1 << 1) | (r2 << 2) | args | cpz | (cpz << 1) | rem_in;
        rem_in = rem >> STRIDE;
        const uint64_t keep = emit & ~rem;
        const __m512i i0 = _mm512_loadu_si512(I + b), i1 = _mm512_loadu_si512(I + b + 32);
        const uint32_t k0 = (uint32_t)_mm_popcnt_u32((uint32_t)keep);
        _mm512_storeu_si512(C2 + o, _mm512_maskz_compress_epi8(keep, _mm512_mask_mov_epi8(c0, tern, _mm512_set1_epi8(C_TERN))));
        _mm512_storeu_si512(I2 + o, _mm512_maskz_compress_epi16((__mmask32)keep, i0));
        _mm512_storeu_si512(I2 + o + k0, _mm512_maskz_compress_epi16((__mmask32)(keep >> 32), i1));
        o += (uint32_t)_mm_popcnt_u64(keep);
        const uint64_t av = args & v, h = hp | cpz | av, nxt = av | (_mm512_test_epi8_mask(r, _mm512_set1_epi8(H_POST)) & emit); // these two end one entry earlier
        // About ten of 61 places are handles: one compress of their positions, and then each column is a look-up in two registers.
        const __m512i at = _mm512_maskz_compress_epi8(h, _mm512_load_si512(iota8s)), t0 = _mm512_loadu_si512(I + b - 1), t1 = _mm512_loadu_si512(I + b + 31);
        const uint32_t cnt = (uint32_t)_mm_popcnt_u64(h); uint64_t hn = _pext_u64(nxt, h), hx = _pext_u64(ix, h);
        _mm512_storeu_si512(S->R + nh, _mm512_permutexvar_epi8(at, _mm512_mask_mov_epi8(c0, sok, _mm512_set1_epi8(C_ARG1)))); // the centre's class says which pattern it was
        _mm512_storeu_si512(S->E + nh, _mm512_permutexvar_epi8(at, cp2));
        __m512i p = _mm512_cvtepu8_epi16(_mm512_castsi512_si256(at)); uint32_t to = nh;
        for (;;)
        {
            const __m512i one = _mm512_set1_epi16(1), p1 = _mm512_add_epi16(p, one), p2 = _mm512_add_epi16(p1, one), p3 = _mm512_mask_add_epi16(p2, (__mmask32)~hn, p2, one);
            _mm512_storeu_si512(S->L + to, _mm512_permutex2var_epi16(t0, p, t1)); _mm512_storeu_si512(S->O + to, _mm512_permutex2var_epi16(t0, p1, t1)); _mm512_storeu_si512(S->X + to, _mm512_permutex2var_epi16(t0, p2, t1));
            const __m512i f = _mm512_permutex2var_epi16(t0, p3, t1); _mm512_storeu_si512(S->F + to, _mm512_mask_add_epi16(f, (__mmask32)hx, f, one));
            if (__builtin_expect(cnt <= 32 || to != nh, 1)) break;
            p = _mm512_cvtepu8_epi16(_mm512_extracti64x4_epi64(at, 1)); to += 32; hn >>= 32; hx >>= 32;
        }
        nh += cnt;
    }
    S->n = nh;
    return o;
}
static uint32_t lastn;
static __attribute__((noinline)) void p2_rounds(uint32_t n, uint32_t ntok)
{
#ifdef V3
    uint32_t rounds = 1, w = 0, same = 0;
    gr[0] = (uint16_t)LS.n;
#else
    uint32_t rounds = 0, w = 0, same = 0;
    LS.n = 0;
#endif
    while (n > 1 && same < 2 && rounds < 48)
    {
        uint8_t* C = bufC[w] + PAD; uint16_t* I = bufI[w] + PAD;
        _mm512_storeu_si512(C - 64, _mm512_setzero_si512());
        _mm512_storeu_si512(C + n, _mm512_setzero_si512());
        _mm512_storeu_si512(I + n, _mm512_set1_epi16((short)ntok));
        const uint32_t shift = same != 0 ? 28 : 0;
        const uint32_t m = p2_round(C - shift, I - shift, n + shift, (1ull << shift) - 1, bufC[w ^ 1] + PAD, bufI[w ^ 1] + PAD, &LS);
        same = m == n ? same + 1 : 0;
        gr[rounds] = (uint16_t)LS.n;
        rounds += 1;
#ifdef SHOWR
        fprintf(stderr, "r%u n %u -> %u h %u\n", rounds, n, m, LS.n); if (rounds > 40) { for (uint32_t i = 0; i < m && i < 60; i += 1) fprintf(stderr, "%u:%u ", (bufC[w ^ 1] + PAD)[i], K[(bufI[w ^ 1] + PAD)[i]]); exit(1); }
#endif
        w ^= 1;
        n = m;
    }
    lastn = n;
    rounds_n = rounds;
}
