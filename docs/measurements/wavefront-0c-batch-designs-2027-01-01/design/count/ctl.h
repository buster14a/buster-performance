// The control pass: which tokens matter is found 64 at a time; a small machine with a stack walks those and writes labels and jumps.
static uint64_t ctrb[MAXN / 64 + 4];                       // closing parentheses of if, while, for and switch (from the stream pass)
static uint16_t evt[MAXN + PAD]; static uint8_t evk[MAXN + PAD]; static uint32_t nev;
static uint8_t tabEv[128] T64;
enum { EV_KW = 1, EV_BR = 2, EV_ELDO = 4, EV_SEMI = 8 };
static void ctl_tables(void)
{
    for (int i = 82; i <= 94; i += 1) if (i != 93) tabEv[i] = EV_KW;
    tabEv[84] |= EV_ELDO; tabEv[87] |= EV_ELDO; tabEv[18] = tabEv[19] = EV_BR; tabEv[22] = EV_SEMI;
}
static __attribute__((noinline)) void pc_events(const uint8_t* restrict k, const uint8_t* restrict pd, uint32_t n)
{
    const __m512i ta = _mm512_load_si512(tabEv), tb = _mm512_load_si512(tabEv + 64);
    uint64_t c_b = 0; unsigned char cy = 0; uint32_t o = 0;
    __m512i i0 = _mm512_load_si512(iota16);
    for (uint32_t b = 0; b < n; b += 64)
    {
        const __m512i kv = _mm512_loadu_si512(k + b), e = _mm512_permutex2var_epi8(ta, kv, tb), pv = _mm512_loadu_si512(pd + b);
        const uint64_t live = _bzhi_u64(~0ull, n - b < 64 ? n - b : 64) & ~(dropb[b >> 6] | openb[b >> 6] | closeb[b >> 6]);
        const uint64_t kw = _mm512_mask_test_epi8_mask(live, e, _mm512_set1_epi8(EV_KW)), br = _mm512_mask_test_epi8_mask(live, e, _mm512_set1_epi8(EV_BR)), ed = _mm512_mask_test_epi8_mask(live, e, _mm512_set1_epi8(EV_ELDO));
        const uint64_t semi = _mm512_mask_test_epi8_mask(live & _mm512_testn_epi8_mask(pv, pv), e, _mm512_set1_epi8(EV_SEMI)), lb = _mm512_cmpeq_epi8_mask(kv, _mm512_set1_epi8(18));
        const uint64_t ctr = ctrb[b >> 6], open = ctr | ed, st = ((open << 1) | c_b) & ~lb; // a body without braces
        c_b = open >> 63;
        unsigned long long sum;
        cy = _addcarry_u64(cy, ~semi, st, &sum);
        // the carry leaves a run of other tokens at the `;` that ends it
        const uint64_t ends = semi & (sum ^ (~semi) ^ st);
        const uint64_t m = kw | br | ctr | ends;
        const __m512i i1 = _mm512_add_epi16(i0, _mm512_set1_epi16(32));
        const uint32_t h = (uint32_t)_mm_popcnt_u32((uint32_t)m);
        _mm512_storeu_si512(evk + o, _mm512_maskz_compress_epi8(m, kv));
        _mm512_storeu_si512(evt + o, _mm512_maskz_compress_epi16((__mmask32)m, i0));
        _mm512_storeu_si512(evt + o + h, _mm512_maskz_compress_epi16((__mmask32)(m >> 32), i1));
        i0 = _mm512_add_epi16(i1, _mm512_set1_epi16(32));
        o += (uint32_t)_mm_popcnt_u64(m);
    }
    evk[o] = evk[o + 1] = 0;
    nev = o;
}
// Frames: what is open. The loops' labels are kept apart, so that break and continue need no search.
typedef struct { uint8_t what, braced; uint16_t at; uint32_t l0, l1, brk, cont; } Frame;
enum { FR_BLOCK, FR_IF, FR_ELSE, FR_WHILE, FR_FOR, FR_DO, FR_SWITCH };
static Frame fr[1024]; static uint64_t cm[MAXN + PAD]; static uint16_t ck[MAXN + PAD]; static uint32_t ncm, nlab, ncond, fd = 1, brk_, cont_;
#define CM(key, op) (ck[c] = (uint16_t)(key), cm[c] = (op), c += 1)
#define LABEL_OP(l) ((uint64_t)WF_MOP_LABEL | (uint64_t)BUSTER_WF_MOP_FLAG_LABEL << 20 | (uint64_t)(l) << 32)
#define JMP_OP(l) ((uint64_t)WF_MOP_JMP_REL32 | (uint64_t)BUSTER_WF_MOP_FLAG_BRANCH << 20 | (uint64_t)(l) << 32)
static __attribute__((noinline)) void pc_walk(void)
{
    uint32_t c = 0, lab = nlab, nc = 0, d = fd, brk = brk_, cont = cont_;
    for (uint32_t i = 0; i < nev; i += 1)
    {
        const uint8_t k = evk[i]; const uint32_t t = evt[i];
        bool body_end = false;
        switch (k)
        {
        case 83: fr[d] = (Frame){ .what = FR_IF, .l0 = lab }; lab += 1; d += 1; break;
        case 85:
            if (fr[d - 1].what == FR_DO && fr[d - 1].at == t) { lbl[nc] = fr[d - 1].l0; fr[d - 1].at = 0xffff; break; }
            fr[d] = (Frame){ .what = FR_WHILE, .l0 = lab, .l1 = lab + 1, .brk = brk, .cont = cont }; CM(t, LABEL_OP(lab)); cont = lab; brk = lab + 1; lab += 2; d += 1; break;
        case 86: fr[d] = (Frame){ .what = FR_FOR, .l0 = lab, .l1 = lab + 1, .brk = brk, .cont = cont }; CM(t, LABEL_OP(lab)); cont = lab + 2; brk = lab + 1; lab += 3; d += 1; break;
        case 87: fr[d] = (Frame){ .what = FR_DO, .l0 = lab, .l1 = lab + 1, .brk = brk, .cont = cont }; CM(t, LABEL_OP(lab)); cont = lab + 2; brk = lab + 1; lab += 3; d += 1; break;
        case 90: fr[d] = (Frame){ .what = FR_SWITCH, .l1 = lab, .brk = brk }; brk = lab; lab += 1; d += 1; break;
        case 17: lbl[nc] = fr[d - 1].l0; nc += 1; break; // the condition's jump
        case 18: if (i != 0 && evt[i - 1] + 1u == t && (evk[i - 1] == 17 || evk[i - 1] == 84 || evk[i - 1] == 87)) fr[d - 1].braced = 1; else { fr[d] = (Frame){ .what = FR_BLOCK, .braced = 1 }; d += 1; } break;
        case 19: if (fr[d - 1].what == FR_BLOCK) { d -= d > 1; } body_end = true; break;
        case 22: body_end = true; break;
        case 91: case 92: CM(t, LABEL_OP(lab)); lab += 1; break;
        case 88: CM(t, JMP_OP(brk)); break;
        case 89: CM(t, JMP_OP(cont)); break;
        case 84: case 94: break;
        case 82: CM(t, JMP_OP(0)); break;
        default: break;
        }
        // The end of a body ends every statement that it was the last part of.
        if (body_end)
            while (d > 1 && (fr[d - 1].what != FR_BLOCK) && (fr[d - 1].braced == (k == 19) || !fr[d - 1].braced || k == 19))
            {
                Frame* f = &fr[d - 1];
                if (f->what == FR_IF && evk[i + 1] == 84 && evt[i + 1] == t + 1) { CM(t, JMP_OP(lab)); CM(t, LABEL_OP(f->l0)); f->what = FR_ELSE; f->braced = 0; f->l0 = lab; lab += 1; break; }
                if (f->what == FR_DO && f->at == 0) { f->at = (uint16_t)(t + 1); break; }
                if (f->what >= FR_WHILE) { if (f->what != FR_SWITCH) CM(t, JMP_OP(f->l0)); CM(t, LABEL_OP(f->l1)); brk = f->brk; cont = f->what == FR_SWITCH ? cont : f->cont; }
                else CM(t, LABEL_OP(f->l0));
                d -= 1;
                if (d > 1 && fr[d - 1].braced) break;
            }
        d = d < 1000 ? d : 1000;
    }
    ncm = c; nlab = lab; ncond = nc; fd = d; brk_ = brk; cont_ = cont;
}
// The names pass: every value's word from the table that its kind names.
static uint64_t bind[1u << 20]; static const uint64_t* base_of[256]; static uint32_t nrun, runs[MAXN];
static __attribute__((noinline)) void pn_names(const uint8_t* restrict k, const uint32_t* restrict data, uint64_t* restrict v)
{
    uint32_t i = 1;
    for (uint32_t r = 0; r < nrun; r += 1)
    {
        const uint32_t e = runs[r];
#pragma clang loop vectorize(disable) unroll_count(4)
        for (; i < e; i += 1) { const uint32_t t = vtok[i]; v[i] = base_of[k[t]][data[t] & 0xfffff]; }
        // a declaration or the end of a scope comes here: one name's word changes
        bind[r & 0xfffff] = e;
    }
}
// Tables and arrays of the pass without a stack of frames (ctl3.h).
static uint16_t eix[MAXN + 2 * PAD], pairx[MAXN + PAD], nsem[MAXN + PAD], endof[MAXN + PAD], hl[MAXN + PAD], bl[MAXN + PAD], jl[MAXN + PAD], cl2[MAXN + PAD]; static uint32_t nh_, nb_, nj_, nc_;
static uint8_t tabHead[128] T64;
enum { HB = 1, HH = 2, HJ = 4, HC = 8, HS = 16, HP = 32 }; // brace, head, jump, case, `;`, head with parentheses
static uint8_t tabKind[128] T64;
static void ctl2_tables(void)
{
    tabHead[18] = tabHead[19] = HB; tabHead[83] = tabHead[85] = tabHead[86] = tabHead[90] = HH | HP; tabHead[84] = tabHead[87] = HH; tabHead[82] = tabHead[88] = tabHead[89] = HJ; tabHead[91] = tabHead[92] = HC; tabHead[22] = HS;
    tabKind[83] = 1; tabKind[84] = 2; tabKind[85] = 3; tabKind[86] = 4; tabKind[87] = 5; tabKind[90] = 6;
}
AI uint32_t pick_events(uint64_t m, __m512i ix0, uint16_t* d, uint32_t n) { const uint32_t h = (uint32_t)_mm_popcnt_u32((uint32_t)m); _mm512_storeu_si512(d + n, _mm512_maskz_compress_epi16((__mmask32)m, ix0)); _mm512_storeu_si512(d + n + h, _mm512_maskz_compress_epi16((__mmask32)(m >> 32), _mm512_add_epi16(ix0, _mm512_set1_epi16(32)))); return n + (uint32_t)_mm_popcnt_u64(m); }
