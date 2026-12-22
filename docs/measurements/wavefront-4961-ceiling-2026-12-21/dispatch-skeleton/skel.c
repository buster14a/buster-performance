// Dispatch skeleton (#5725, #5735): one pass over a compiler's real body-token stream, the same work a token, the next step chosen by
//   a  compare-and-branch tests in the lowerer's order      b  one central indirect call on (state, class)
//   c  a handler per (state, class), each ending in its own indirect jump      d  a generated script of direct calls, run once
//   e  like d, but only where the predictor would have to choose (not built)
// usage: skel TRACE.wfr ARM [semantic 0|1|2] [chunk tokens for d] [passes] [fresh 0|1]
#define _GNU_SOURCE
#include "pmc.h"
#include "wfr.h"
#include <immintrin.h>

enum
{
    IDENT, INT, LIT, LP, RP, LB, RB, LK, RK, SEMI, COMMA, COLON, QUEST, MEMB, ASG, CASG, LOGIC, ADD, STAR, AMP, BIN, CMP, NOT, INCDEC, TYPE, SIZEOF, RETURN, IF, WHILE, ELSE, FOR, DO, BREAK, CONTINUE,
    SWITCH, CASE, DEFAULT, GOTO, OTHER, N_CLS
};
enum { S_STMT, S_OPD, S_OPR, S_DECL };

typedef struct S
{
    uint64_t p, mc, a, b;
} S;

static uint8_t* C;   // class
static uint8_t* X;   // state * 40 + class
static uint8_t* RED; // reductions
static uint8_t* SEM; // semantic bit
static uint8_t* CTL; // ')' that ends a control clause
static uint32_t* D;
static uint64_t ring[8192 + 8] __attribute__((aligned(64)));
static uint64_t binds[8192] __attribute__((aligned(64)));
static uint32_t n;

static const uint8_t is_unary[N_CLS] = {[ADD] = 1, [STAR] = 1, [AMP] = 1, [NOT] = 1, [INCDEC] = 1};
static const uint8_t is_postfix[N_CLS] = {[MEMB] = 1, [LB] = 1, [INCDEC] = 1, [LP] = 1};
static const uint8_t op_of[N_CLS] = {[ASG] = 2, [CASG] = 2, [LOGIC] = 3, [ADD] = 1, [STAR] = 1, [AMP] = 1, [BIN] = 1, [CMP] = 1, [QUEST] = 3};

// The work of one token: about 70 instructions with the parallelism of the lowerer's, two loads of recent mops, two stores, a branch on
// a fact about the name, and a loop over the operators this token reduces.
static inline __attribute__((always_inline)) S work(S s, uint64_t k)
{
    const uint64_t t = s.p;
    const uint64_t d = D[t];
    const uint64_t b = binds[d & 8191u];
    uint64_t x = b + k * UINT64_C(0x9E37);
    uint64_t y = (b >> 8) ^ d;
    uint64_t z = ring[(s.mc - 1u) & 8191u] + (k << 3);
    uint64_t w = ring[(s.mc - 2u) & 8191u] ^ (k * 5u);
    x ^= x >> 7;
    y += y << 3;
    z ^= z >> 9;
    w += w << 5;
    x += y & 0xffu;
    z += w & 0xff00u;
    y ^= z >> 11;
    w ^= x << 2;
    x ^= x >> 13;
    y += y << 7;
    z ^= z >> 3;
    w += w << 11;
    x += (z | k) & 0xfffu;
    y ^= w >> 17;
    z += x << 1;
    w ^= y >> 5;
    __asm__ volatile("" : "+r"(x), "+r"(y), "+r"(z), "+r"(w));
    x = (x & 0xffffu) != 0u ? x + 3u : y;
    y = (y & 0x700u) != 0u ? y ^ (k + 1u) : z;
    z ^= z >> 21;
    w += w << 9;
    x ^= w & 0x7fu;
    y += z & 0x3fu;
    ring[s.mc & 8191u] = x | (k << 56);
    ring[(s.mc + 1u) & 8191u] = y ^ z;
    s.mc += 1u + (x & 1u);
    if (SEM[t] != 0u)
    {
        s.a += x ^ (y >> 3);
        s.b ^= z + k;
        s.a ^= s.a >> 5;
        __asm__ volatile("" : "+r"(s.a));
    }
    else
    {
        s.b += y ^ (x >> 9);
        s.a ^= w + (k << 2);
        s.b ^= s.b >> 7;
        __asm__ volatile("" : "+r"(s.b));
    }
    for (uint32_t r = RED[t]; r != 0u; r -= 1u)
    {
        const uint64_t l = ring[(s.mc - 1u) & 8191u];
        const uint64_t v = ring[(s.mc - 3u) & 8191u];
        ring[s.mc & 8191u] = (l ^ (v >> 7)) + (l << 3) + k;
        s.mc += 1u + (v & 1u);
        s.a ^= l + v;
        __asm__ volatile("" : "+r"(s.a));
    }
    s.p = t + 1u;
    return s;
}

typedef S(__attribute__((regcall)) * H)(S);
#define CLS40(M, st) M(st, 0) M(st, 1) M(st, 2) M(st, 3) M(st, 4) M(st, 5) M(st, 6) M(st, 7) M(st, 8) M(st, 9) M(st, 10) M(st, 11) M(st, 12) M(st, 13) M(st, 14) M(st, 15) M(st, 16) M(st, 17) M(st, 18) M(st, 19) \
    M(st, 20) M(st, 21) M(st, 22) M(st, 23) M(st, 24) M(st, 25) M(st, 26) M(st, 27) M(st, 28) M(st, 29) M(st, 30) M(st, 31) M(st, 32) M(st, 33) M(st, 34) M(st, 35) M(st, 36) M(st, 37) M(st, 38) M(st, 39)
#define ALL(M) CLS40(M, 0) CLS40(M, 1) CLS40(M, 2) CLS40(M, 3)

#define RET(st, c) static __attribute__((regcall, noinline)) S r_##st##_##c(S s) { return work(s, st * 40u + c); }
ALL(RET)
#define RET_ENTRY(st, c) r_##st##_##c,
static const H ret_tab[161] = {ALL(RET_ENTRY)};

static const H thr_tab[161];
#define THR(st, c) static __attribute__((regcall, noinline)) S t_##st##_##c(S s) { s = work(s, st * 40u + c); __attribute__((musttail)) return thr_tab[X[s.p]](s); }
ALL(THR)
static __attribute__((regcall, noinline)) S t_done(S s) { return s; }
#define THR_ENTRY(st, c) t_##st##_##c,
static const H thr_tab[161] = {ALL(THR_ENTRY) t_done};

static __attribute__((noinline)) S arm_b(S s)
{
    while (s.p < n)
    {
        s = ret_tab[X[s.p]](s);
    }
    return s;
}

#define W(K) s = work(s, (uint64_t)(K))
static __attribute__((noinline)) S arm_a(S s)
{
    uint8_t c, c1;
stmt:
    if (s.p >= n) { return s; }
    c = C[s.p];
    if (c == IDENT)
    {
        c1 = C[s.p + 1u];
        if (c1 == COLON) { W(1); W(2); goto stmt; }
        if (c1 == ASG && C[s.p + 3u] == SEMI && (C[s.p + 2u] == INT || C[s.p + 2u] == IDENT)) { W(3); W(4); W(5); W(6); goto stmt; }
        if (c1 == IDENT || (c1 == STAR && X[s.p + 2u] / 40u == S_DECL)) { W(7); goto decl; }
        goto operand;
    }
    if (c == RK) { W(8); goto stmt; }
    if (((c - IF) & ~1) == 0) { W(9); if (C[s.p] == LP) { W(10); } goto operand; }
    if (c == LP) { goto operand; }
    if (c == RETURN) { W(11); if (C[s.p] == SEMI) { W(12); goto stmt; } goto operand; }
    switch (c)
    {
        case TYPE: W(13); goto decl;
        case SEMI: W(14); goto stmt;
        case LK: W(15); goto stmt;
        case ELSE: W(16); goto stmt;
        case FOR: W(17); if (C[s.p] == LP) { W(18); } goto stmt;
        case BREAK: W(19); goto stmt;
        case CONTINUE: W(20); goto stmt;
        case DO: W(21); goto stmt;
        case SWITCH: W(22); goto operand;
        case CASE: W(23); goto operand;
        case DEFAULT: W(24); goto oper;
        case GOTO: W(25); goto operand;
        default: goto operand;
    }
decl:
    if (s.p >= n) { return s; }
    c = C[s.p];
    if (c == IDENT) { W(26); goto oper; }
    if (c == STAR) { W(27); goto decl; }
    if (c == TYPE) { W(28); goto decl; }
    goto oper;
operand:
    if (s.p >= n) { return s; }
    c = C[s.p];
    if (c == IDENT)
    {
        c1 = C[s.p + 1u];
        if (c1 == LP) { W(29); W(30); if (C[s.p] == RP) { W(31); goto oper; } goto operand; }
        W(32);
        goto oper;
    }
    if (c == INT) { W(33); goto oper; }
    if (is_unary[c] != 0u) { W(34); goto operand; }
    if (c == LP)
    {
        c1 = C[s.p + 1u];
        if (c1 == TYPE || c1 == LK) { W(35); goto decl; }
        W(36);
        goto operand;
    }
    switch (c)
    {
        case LIT: W(37); goto oper;
        case SIZEOF: W(38); goto operand;
        case TYPE: W(39); goto decl;
        case LK: W(40); goto operand;
        case OTHER: W(41); goto oper;
        case RETURN: case IF: case WHILE: case FOR: case BREAK: case CONTINUE: case SWITCH: case CASE: case DEFAULT: case GOTO: case DO: case ELSE: goto stmt;
        default: goto oper;
    }
oper:
    for (;;)
    {
        if (s.p >= n) { return s; }
        while (is_postfix[C[s.p]] != 0u)
        {
            c = C[s.p];
            if (c == MEMB) { W(42); W(43); continue; }
            if (c == LB) { W(44); goto operand; }
            if (c == INCDEC) { W(45); continue; }
            W(46);
            goto operand;
        }
        c = C[s.p];
        if (c == RP)
        {
            const uint8_t ctl = CTL[s.p];
            const uint8_t cast = X[s.p + 1u] / 40u == S_OPD;
            W(47);
            if (ctl != 0u) { goto stmt; }
            if (cast != 0u) { goto operand; }
            continue;
        }
        const uint8_t op = op_of[c];
        if (op == 0u) { break; }
        if (op == 1u) { W(48); goto operand; }
        if (op == 2u) { W(49); goto operand; }
        W(50);
        goto operand;
    }
    // The caller looks at the token that ended the expression again.
    if (c == SEMI) { W(51); goto stmt; }
    if (c == COMMA) { W(52); if (X[s.p] / 40u == S_DECL) { goto decl; } goto operand; }
    if (c == RB) { W(53); goto oper; }
    if (c == COLON) { const uint8_t st = X[s.p + 1u] / 40u; W(54); if (st == S_STMT) { goto stmt; } goto operand; }
    if (c == RK) { W(55); goto stmt; }
    if (c == IDENT || c == INT || c == LIT) { goto operand; }
    W(56);
    goto stmt;
}

// The script: call rel32 a token, ret at the end of each chunk. Sixteen a step.
static uint8_t* script_rw;
static uint8_t* script_rx;
static int32_t rel_base[256];
static __attribute__((noinline)) void script_make(uint8_t* rw, const uint8_t* rx, const uint8_t* x, uint32_t count)
{
    // Byte i * 5 holds e8, the four after it the target less the address behind the call.
    static const uint8_t spread[64] __attribute__((aligned(64))) = {
        64, 0, 1, 2, 3, 64, 4, 5, 6, 7, 64, 8, 9, 10, 11, 64, 12, 13, 14, 15, 64, 16, 17, 18, 19, 64, 20, 21, 22, 23, 64, 24, 25, 26, 27, 64, 28, 29, 30, 31,
        64, 32, 33, 34, 35, 64, 36, 37, 38, 39, 64, 40, 41, 42, 43, 64, 44, 45, 46, 47};
    const __m512i vs = _mm512_load_si512(spread);
    const __m512i e8 = _mm512_set1_epi8((char)0xe8);
    const __m512i step = _mm512_mullo_epi32(_mm512_setr_epi32(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16), _mm512_set1_epi32(5));
    for (uint32_t i = 0u; i < count; i += 12u)
    {
        const __m512i idx = _mm512_cvtepu8_epi32(_mm_loadu_si128((const __m128i*)(const void*)(x + i)));
        const __m512i tgt = _mm512_i32gather_epi32(idx, rel_base, 4);
        const __m512i rel = _mm512_sub_epi32(tgt, _mm512_add_epi32(_mm512_set1_epi32((int32_t)(uint32_t)((uintptr_t)rx + (uint64_t)i * 5u)), step));
        _mm512_storeu_si512(rw + (size_t)i * 5u, _mm512_permutex2var_epi8(rel, vs, e8));
    }
    rw[(size_t)count * 5u] = 0xc3;
}

// Runs the script at `f` with the state in regcall's registers (rax, rcx, rdx, rdi).
static inline __attribute__((always_inline)) S script_run(S s, const uint8_t* f)
{
    return ((H)(uintptr_t)f)(s);
}

static __attribute__((noinline)) S arm_d(S s, uint32_t chunk, uint32_t ring_bytes, uint64_t* gen_cycles)
{
    uint64_t off = 0u;
    uint64_t g = 0u;
    while (s.p < n)
    {
        const uint32_t m = n - (uint32_t)s.p < chunk ? n - (uint32_t)s.p : chunk;
        if (off + (uint64_t)m * 5u + 128u > ring_bytes)
        {
            off = 0u;
        }
        const uint64_t t0 = gen_cycles != NULL ? __rdtsc() : 0u;
        script_make(script_rw + off, script_rx + off, X + s.p, m);
        g += gen_cycles != NULL ? __rdtsc() - t0 : 0u;
        s = script_run(s, script_rx + off);
        off = (off + (uint64_t)m * 5u + 127u) & ~UINT64_C(63);
    }
    if (gen_cycles != NULL)
    {
        *gen_cycles = g;
    }
    return s;
}

static uint8_t class_of(uint8_t k)
{
    uint8_t c = OTHER;
    switch (k)
    {
        case T_IDENT: c = IDENT; break;
        case T_INT: c = INT; break;
        case T_STR: case T_CHAR: case T_INT64: case T_FLOAT: case T_SPELL: c = LIT; break;
        case T_LP: c = LP; break;
        case T_RP: c = RP; break;
        case T_LB: c = LK; break; // braces below by the engine's names
        case T_RB: c = RK; break;
        case T_LK: c = LB; break;
        case T_RK: c = RB; break;
        case T_SEMI: c = SEMI; break;
        case T_COMMA: c = COMMA; break;
        case T_COLON: c = COLON; break;
        case T_QUEST: c = QUEST; break;
        case T_DOT: case T_ARROW: c = MEMB; break;
        case T_TILDE: case T_NOT: c = NOT; break;
        case T_ASG: c = ASG; break;
        case T_LOR: case T_LAND: c = LOGIC; break;
        case T_BOR: case T_BXOR: case T_SHL: case T_SHR: case T_SLASH: case T_PCT: c = BIN; break;
        case T_AMP: c = AMP; break;
        case T_EQ: case T_NE: case T_LT: case T_LE: case T_GT: case T_GE: c = CMP; break;
        case T_PLUS: case T_MINUS: c = ADD; break;
        case T_STAR: c = STAR; break;
        case T_DEC: case T_INC: c = INCDEC; break;
        case K_VOID: case K_CHAR: case K_SHORT: case K_INT: case K_LONG: case K_UNSIGNED: case K_SIGNED: case K_STRUCT: case K_UNION: case K_ENUM: case K_TYPEDEF: case K_STATIC: case K_EXTERN: case K_CONST:
        case K_VOLATILE: case K_INLINE: case K_RESTRICT: case K_BOOL: case K_FLOAT: case K_DOUBLE: case K_AUTO: case K_REGISTER: case K_INT128: case K_COMPLEX: c = TYPE; break;
        case K_SIZEOF: case K_ALIGNOF: c = SIZEOF; break;
        case K_RETURN: c = RETURN; break;
        case K_IF: c = IF; break;
        case K_WHILE: c = WHILE; break;
        case K_ELSE: c = ELSE; break;
        case K_FOR: c = FOR; break;
        case K_DO: c = DO; break;
        case K_BREAK: c = BREAK; break;
        case K_CONTINUE: c = CONTINUE; break;
        case K_SWITCH: c = SWITCH; break;
        case K_CASE: c = CASE; break;
        case K_DEFAULT: c = DEFAULT; break;
        case K_GOTO: c = GOTO; break;
        default: c = (k > T_ASG && k <= T_SHRA) ? CASG : OTHER; break;
    }
    return c;
}

int main(int argc, char** argv)
{
    const Rec r = rec_load(argv[1]);
    const char arm = argv[2][0];
    const int sem = argc > 3 ? atoi(argv[3]) : 1;
    const uint32_t chunk = argc > 4 ? (uint32_t)atoi(argv[4]) : 4096u;
    const int passes = argc > 5 ? atoi(argv[5]) : 1;
    const int fresh = argc > 6 ? atoi(argv[6]) : 0;
    const uint32_t cap = r.h->n_toks + 4096u;
    C = calloc(cap, 1u);
    X = calloc(cap, 1u);
    RED = calloc(cap, 1u);
    SEM = calloc(cap, 1u);
    CTL = calloc(cap, 1u);
    D = calloc(cap, 4u);
    for (uint32_t i = 0u; i < 8192u; i += 1u)
    {
        binds[i] = i * UINT64_C(0x9E3779B97F4A7C15);
    }
    static uint8_t stk[65536];
    static uint8_t pst[65536];
    uint64_t rng = 88172645463325252u;
    uint64_t redsum = 0u;
    for (uint32_t f = 0u; f < r.h->n_funcs; f += 1u)
    {
        const RecFunc* const fn = rec_func(&r, f);
        const RecTok* const t = r.toks + fn->tok_start;
        uint32_t st = S_STMT;
        uint32_t sp = 0u; // operators
        uint32_t pp = 0u; // parens
        uint32_t tern = 0u;
        uint8_t pend = 0u;
        for (uint32_t i = 0u; i < fn->tok_count; i += 1u, n += 1u)
        {
            const uint8_t c = class_of(t[i].kind);
            C[n] = c;
            X[n] = (uint8_t)(st * 40u + c);
            D[n] = t[i].data;
            rng ^= rng << 13;
            rng ^= rng >> 7;
            rng ^= rng << 17;
            const uint32_t h = (t[i].data * 2654435761u) >> 16;
            SEM[n] = sem == 0 ? 0u : sem == 1 ? (uint8_t)(c == IDENT && (h & 3u) == 0u) : (uint8_t)((rng >> 20) % 100u < 21u);
            uint32_t red = 0u;
            static const uint8_t prec[N_CLS] = {[QUEST] = 3, [ASG] = 2, [CASG] = 2, [LOGIC] = 4, [CMP] = 7, [BIN] = 8, [AMP] = 6, [ADD] = 9, [STAR] = 10};
            if (st == S_OPD || st == S_STMT)
            {
                if (is_unary[c] != 0u) { stk[sp++] = 14u; }
            }
            else if (st == S_OPR && prec[c] != 0u)
            {
                while (sp != 0u && stk[sp - 1u] != 0u && (c == ASG || c == CASG || c == QUEST ? stk[sp - 1u] > prec[c] : stk[sp - 1u] >= prec[c])) { sp -= 1u; red += 1u; }
                stk[sp++] = prec[c];
            }
            uint32_t ns = st;
            switch (c)
            {
                case LP: case LB:
                    stk[sp++] = 0u;
                    pst[pp++] = pend != 0u && c == LP ? 1u : (st == S_OPD && c == LP && (class_of(t[i + 1u].kind) == TYPE) ? 2u : 0u);
                    pend = 0u;
                    ns = S_OPD;
                    break;
                case RP: case RB:
                    while (sp != 0u && stk[sp - 1u] != 0u) { sp -= 1u; red += 1u; }
                    sp -= sp != 0u;
                    pp -= pp != 0u;
                    CTL[n] = pst[pp] == 1u;
                    ns = pst[pp] == 1u ? S_STMT : pst[pp] == 2u ? S_OPD : S_OPR;
                    break;
                case SEMI: case LK: case RK:
                    while (sp != 0u && stk[sp - 1u] != 0u) { sp -= 1u; red += 1u; }
                    ns = S_STMT;
                    tern = c == SEMI ? 0u : tern;
                    break;
                case COMMA:
                    while (sp != 0u && stk[sp - 1u] != 0u) { sp -= 1u; red += 1u; }
                    ns = S_OPD;
                    break;
                case COLON:
                    while (sp != 0u && stk[sp - 1u] > 3u) { sp -= 1u; red += 1u; }
                    ns = tern != 0u ? S_OPD : S_STMT;
                    tern -= tern != 0u;
                    break;
                case QUEST: tern += 1u; ns = S_OPD; break;
                case IDENT: case INT: case LIT: case OTHER: ns = S_OPR; break;
                case TYPE: ns = S_DECL; break;
                case INCDEC: ns = st == S_OPR ? S_OPR : S_OPD; break;
                case STAR: ns = st == S_DECL ? S_DECL : S_OPD; break;
                case IF: case WHILE: case FOR: case SWITCH: pend = 1u; ns = S_OPD; break;
                case ELSE: case DO: ns = S_STMT; break;
                case BREAK: case CONTINUE: case DEFAULT: ns = S_OPR; break;
                default: ns = S_OPD; break;
            }
            RED[n] = (uint8_t)(red < 7u ? red : 7u);
            redsum += RED[n];
            st = ns;
        }
    }
    X[n] = 160u;
    C[n] = SEMI;
    if (arm == 'x')
    {
        uint32_t hist[161] = {0};
        for (uint32_t i = 0u; i < n; i += 1u) { hist[X[i]] += 1u; }
        uint32_t used = 0u;
        for (uint32_t i = 0u; i < 160u; i += 1u) { used += hist[i] != 0u; }
        printf("tokens %u, reductions %llu, (state, class) pairs used %u\n", n, (unsigned long long)redsum, used);
        for (uint32_t i = 0u; i < 160u; i += 1u) { if (hist[i] > n / 200u) { printf("  state %u class %u: %.3f\n", i / 40u, i % 40u, (double)hist[i] / n); } }
        return 0;
    }
    const uint32_t ring_bytes = fresh != 0 ? n * 5u + (n / chunk + 2u) * 128u : 65536u;
    const size_t map_bytes = ((size_t)ring_bytes + 4095u) & ~(size_t)4095u;
    if (arm == 'd')
    {
        const int fd = memfd_create("script", 0u);
        if (fd < 0 || ftruncate(fd, (off_t)map_bytes) != 0) { return 3; }
        // Near the handlers, so that rel32 reaches: below the executable's text.
        void* const want = (void*)(((uintptr_t)r_0_0 & ~UINT64_C(0x3fffff)) - (map_bytes + (UINT64_C(1) << 24)));
        script_rw = mmap(NULL, map_bytes, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_POPULATE, fd, 0);
        script_rx = mmap(want, map_bytes, PROT_READ | PROT_EXEC, MAP_SHARED | MAP_POPULATE, fd, 0);
        if (script_rw == MAP_FAILED || script_rx == MAP_FAILED) { return 3; }
        for (uint32_t i = 0u; i < 160u; i += 1u) { rel_base[i] = (int32_t)(uint32_t)(uintptr_t)ret_tab[i]; }
        const int64_t dist = (int64_t)((intptr_t)r_0_0 - (intptr_t)script_rx);
        if (dist > INT32_MAX || dist < INT32_MIN) { printf("too far\n"); return 3; }
    }
    const uint64_t raw0 = getenv("RAW0") != NULL ? strtoull(getenv("RAW0"), NULL, 16) : 0u;
    const uint64_t raw1 = getenv("RAW1") != NULL ? strtoull(getenv("RAW1"), NULL, 16) : 0u;
    const Pmc p = pmc_open(raw0, raw1);
    for (int pass = 0; pass < passes; pass += 1)
    {
        S s = {0u, 4u, 1u, 2u};
        uint64_t c[6];
        uint64_t gen = 0u;
        pmc_begin(&p);
        s = arm == 'a' ? arm_a(s) : arm == 'b' ? arm_b(s) : arm == 'c' ? thr_tab[X[0]](s) : arm_d(s, chunk, ring_bytes, getenv("GEN") != NULL ? &gen : NULL);
        pmc_end(&p, c);
        printf("%s arm %c sem %d chunk %u fresh %d pass %d: cycles/token %.2f  insns/token %.1f  misses/token %.4f", strrchr(argv[1], '/') + 1, arm, sem, chunk, fresh, pass, (double)c[0] / n, (double)c[1] / n, (double)c[2] / n);
        if (raw0 != 0u) { printf("  raw0/token %.4f raw1/token %.4f", (double)c[raw1 != 0u ? 3 : 4] / n, (double)c[raw1 != 0u ? 4 : 5] / n); }
        if (gen != 0u) { printf("  generator %.2f tsc/token", (double)gen / n); }
        printf("  end %u %llx\n", (uint32_t)s.p - n, (unsigned long long)(s.a ^ s.b ^ s.mc));
    }
    return 0;
}
