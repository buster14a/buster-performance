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
static uint8_t* FB;  // first token of a function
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
#if defined(CHAIN) && CHAIN
    // The first version of this work: z and w start from the last two mops, so every token waits for the one before (29 cycles a token
    // even with every branch predicted, where the lowerer needs 12.5 to 16).
    uint64_t z = ring[(s.mc - 1u) & 8191u] + (k << 3);
    uint64_t w = ring[(s.mc - 2u) & 8191u] ^ (k * 5u);
#else
    uint64_t z = (d << 9) + (k << 3);
    uint64_t w = (b >> 13) ^ (k * 5u);
#endif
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

#if defined(SHARED) && SHARED
// Every site calls the one copy of its token's work.
#define SHW(K) static __attribute__((regcall, noinline)) S w_##K(S s) { return work(s, (uint64_t)(K)); }
SHW(1)
SHW(2)
SHW(3)
SHW(4)
SHW(5)
SHW(6)
SHW(7)
SHW(8)
SHW(9)
SHW(10)
SHW(11)
SHW(12)
SHW(13)
SHW(14)
SHW(15)
SHW(16)
SHW(17)
SHW(18)
SHW(19)
SHW(20)
SHW(21)
SHW(22)
SHW(23)
SHW(24)
SHW(25)
SHW(26)
SHW(27)
SHW(28)
SHW(29)
SHW(30)
SHW(31)
SHW(32)
SHW(33)
SHW(34)
SHW(35)
SHW(36)
SHW(37)
SHW(38)
SHW(39)
SHW(40)
SHW(41)
SHW(42)
SHW(43)
SHW(44)
SHW(45)
SHW(46)
SHW(47)
SHW(48)
SHW(49)
SHW(50)
SHW(51)
SHW(52)
SHW(53)
SHW(54)
SHW(55)
SHW(56)
#define W(K) s = w_##K(s)
#else
#define W(K) s = work(s, (uint64_t)(K))
#endif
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

// Primed tests: the same tests as arm a, but at each statement start and each operand start one jump first, to a 16-byte stub chosen by
// the longest known symbol that starts there. The stub jumps straight back, so all it changes is the branch history the tests see.
static uint16_t* P;
#define PRIME(SYM) do { uint64_t q_ = (SYM); __asm__ volatile("leaq 1f(%%rip), %%rax\n shlq $4, %0\n addq %0, %%rax\n jmp *%%rax\n .pushsection .text.prime,\"ax\",@progbits\n .p2align 6\n" \
    "1:\n .rept 1200\n jmp 2f\n .p2align 4\n .endr\n .popsection\n2:\n" : "+r"(q_) : : "rax", "cc"); } while (0)
static __attribute__((noinline)) S arm_h(S s)
{
    uint8_t c, c1;
stmt:
    if (s.p >= n) { return s; }
    PRIME(P[s.p]);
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
    PRIME(P[s.p]);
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

// Fused handlers where the lowerer could have them. OS: the symbol of an operand start: a leaf and the token after it. TS: the symbol of a
// statement start. Both depend on the token kinds alone. fs: statement starts too; else only operands, in today's tests otherwise.
enum { O_GEN, O_ID_END, O_ID_RP, O_ID_OP, O_ID_RPSEMI, O_ID_RPRP, O_INT_END, O_INT_RP, O_INT_OP, O_INT_RPSEMI, O_INT_RPRP, O_MEM_END, O_MEM_RP, O_MEM_OP, O_MEM2_END, O_MEM2_OP, O_CALL, O_CALL0, O_CAST, O_PAREN, O_UNARY, O_INDEX, O_ID_RPLK, O_INT_RPLK, O_COUNT };
enum { T_GEN, T_SET_INT, T_SET_ID, T_SET, T_MEMSET, T_CALL_, T_DECL_TT, T_DECL_TP, T_IF, T_IFNOT, T_CLOSE, T_CLOSE2, T_RET, T_RET_INT, T_RET_ID, T_TYPE, T_ASSERT0, T_BREAK, T_IFID_OP, T_IFMEM_OP, T_CLOSEELSE, T_MEM2SET, T_COUNT };
static uint8_t* OS;
static uint8_t* TS;
static bool is_binop(uint8_t c) { return c == ADD || c == STAR || c == AMP || c == BIN || c == CMP; }
static uint32_t follow_of(uint32_t t) // 0 end, 1 ')', 2 operator, 3 `) ;`, 4 `) )`, 5 `) {`, 6 other
{
    const uint8_t c = C[t];
    const uint8_t d = C[t + 1u];
    return c == SEMI || c == COMMA || c == RB ? 0u : c == RP ? (d == SEMI ? 3u : d == RP ? 4u : d == LK ? 5u : 1u) : is_binop(c) || c == ASG || c == CASG ? 2u : 6u;
}
static void syms_make(void)
{
    OS = calloc(n + 8u, 1u);
    TS = calloc(n + 8u, 1u);
    static const uint8_t id_f[7] = {O_ID_END, O_ID_RP, O_ID_OP, O_ID_RPSEMI, O_ID_RPRP, O_ID_RPLK, O_GEN};
    static const uint8_t int_f[7] = {O_INT_END, O_INT_RP, O_INT_OP, O_INT_RPSEMI, O_INT_RPRP, O_INT_RPLK, O_GEN};
    static const uint8_t mem_f[7] = {O_MEM_END, O_MEM_RP, O_MEM_OP, O_MEM_RP, O_MEM_RP, O_MEM_RP, O_GEN};
    static const uint8_t mem2_f[7] = {O_MEM2_END, O_GEN, O_MEM2_OP, O_GEN, O_GEN, O_GEN, O_GEN};
    for (uint32_t t = 0u; t + 12u < n; t += 1u)
    {
        const uint8_t* const c = C + t;
        uint8_t o = O_GEN;
        if (c[0] == IDENT)
        {
            if (c[1] == MEMB && c[2] == IDENT) { o = c[3] == MEMB && c[4] == IDENT ? mem2_f[follow_of(t + 5u)] : mem_f[follow_of(t + 3u)]; }
            else if (c[1] == LP) { o = c[2] == RP ? O_CALL0 : O_CALL; }
            else if (c[1] == LB) { o = O_INDEX; }
            else { o = id_f[follow_of(t + 1u)]; }
        }
        else if (c[0] == INT) { o = int_f[follow_of(t + 1u)]; }
        else if (c[0] == LP) { o = c[1] == TYPE || c[1] == LK ? O_CAST : O_PAREN; }
        else if (is_unary[c[0]] != 0u) { o = O_UNARY; }
        OS[t] = o;
        // Only where the token after a ')' does not start a new state by itself (a control clause or a cast ends there).
        if ((o == O_ID_RPSEMI || o == O_INT_RPSEMI) && CTL[t + 1u] != 0u) { OS[t] = o == O_ID_RPSEMI ? O_ID_RP : O_INT_RP; }
        if ((o == O_ID_RPRP || o == O_INT_RPRP) && (CTL[t + 1u] != 0u || X[t + 2u] / 40u != S_OPR)) { OS[t] = o == O_ID_RPRP ? O_ID_RP : O_INT_RP; }
        if ((o == O_ID_RPLK || o == O_INT_RPLK) && CTL[t + 1u] == 0u) { OS[t] = o == O_ID_RPLK ? O_ID_RP : O_INT_RP; }
        uint8_t v = T_GEN;
        const bool op3 = is_binop(c[3]) || c[3] == ASG;
        if (c[0] == IDENT)
        {
            if (c[1] == ASG) { v = c[3] == SEMI && c[2] == INT ? T_SET_INT : c[3] == SEMI && c[2] == IDENT ? T_SET_ID : T_SET; }
            else if (c[1] == LP) { v = T_CALL_; }
            else if (c[1] == MEMB && c[2] == IDENT && c[3] == ASG) { v = T_MEMSET; }
            else if (c[1] == MEMB && c[2] == IDENT && c[3] == MEMB && c[4] == IDENT && c[5] == ASG) { v = T_MEM2SET; }
            else if (c[1] == IDENT) { v = T_DECL_TT; }
            else if (c[1] == STAR && X[t + 2u] / 40u == S_DECL && c[2] == IDENT) { v = T_DECL_TP; }
        }
        else if (c[0] == IF && c[1] == LP)
        {
            v = c[2] == NOT ? T_IFNOT : c[2] == IDENT && op3 ? T_IFID_OP : c[2] == IDENT && c[3] == MEMB && c[4] == IDENT && (is_binop(c[5]) || c[5] == ASG) ? T_IFMEM_OP : T_IF;
        }
        else if (c[0] == RK) { v = c[1] == RK ? T_CLOSE2 : c[1] == ELSE ? T_CLOSEELSE : T_CLOSE; }
        else if (c[0] == RETURN) { v = c[1] == SEMI ? T_GEN : c[1] == INT && c[2] == SEMI ? T_RET_INT : c[1] == IDENT && c[2] == SEMI ? T_RET_ID : T_RET; }
        else if (c[0] == TYPE) { v = T_TYPE; }
        else if (c[0] == LP && c[1] == LP && c[2] == TYPE && c[3] == RP && c[4] == LP && c[5] == INT && c[6] == RP && c[7] == RP) { v = T_ASSERT0; }
        else if (c[0] == BREAK && c[1] == SEMI) { v = T_BREAK; }
        TS[t] = v;
        for (uint32_t i = 1u; i < 9u && (FB[t + i - 1u] == 0u || i == 1u); i += 1u) { if (FB[t + i] != 0u) { OS[t] = O_GEN; TS[t] = T_GEN; break; } }
    }
}

static inline __attribute__((always_inline)) S arm_g_impl(S s, const bool fs)
{
    uint8_t c, c1;
stmt:
    if (s.p >= n) { return s; }
    if (fs)
    {
        static const void* const st[T_COUNT] = {&&s_gen, &&s_ident_set_int, &&s_ident_set_id, &&s_ident_set, &&s_mem_set, &&s_call, &&s_decl_tt, &&s_decl_tp, &&s_if, &&s_ifnot, &&s_close, &&s_close2, &&s_ret, &&s_ret_int, &&s_ret_id, &&s_type, &&s_assert0,
            &&s_break, &&s_ifid_op, &&s_ifmem_op, &&s_closeelse, &&s_mem2_set};
        goto *st[TS[s.p]];
        s_ident_set_int: W(3); W(4); W(5); W(6); goto stmt;
        s_ident_set_id: W(3); W(4); W(5); W(6); goto stmt;
        s_ident_set: W(32); W(49); goto operand;
        s_mem_set: W(32); W(42); W(43); W(49); goto operand;
        s_mem2_set: W(32); W(42); W(43); W(42); W(43); W(49); goto operand;
        s_call: W(29); W(30); goto operand;
        s_decl_tt: W(7); W(26); goto oper;
        s_decl_tp: W(7); W(27); W(26); goto oper;
        s_type: W(13); goto decl;
        s_if: W(9); W(10); goto operand;
        s_ifnot: W(9); W(10); W(34); goto operand;
        s_ifid_op: W(9); W(10); W(32); W(48); goto operand;
        s_ifmem_op: W(9); W(10); W(32); W(42); W(43); W(48); goto operand;
        s_close: W(8); goto stmt;
        s_close2: W(8); W(8); goto stmt;
        s_closeelse: W(8); W(16); goto stmt;
        s_ret: W(11); goto operand;
        s_ret_int: W(11); W(33); W(51); goto stmt;
        s_ret_id: W(11); W(32); W(51); goto stmt;
        s_break: W(19); W(51); goto stmt;
        s_assert0: W(36); W(35); W(39); W(47); W(36); W(33); W(47); W(47); goto stmt;
        s_gen:;
    }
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
    {
        static const void* const ot[O_COUNT] = {&&o_gen, &&o_id_end, &&o_id_rp, &&o_id_op, &&o_id_rpsemi, &&o_id_rprp, &&o_int_end, &&o_int_rp, &&o_int_op, &&o_int_rpsemi, &&o_int_rprp, &&o_mem_end, &&o_mem_rp, &&o_mem_op,
            &&o_mem2_end, &&o_mem2_op, &&o_call, &&o_call0, &&o_cast, &&o_paren, &&o_unary, &&o_index, &&o_id_rplk, &&o_int_rplk};
        goto *ot[OS[s.p]];
        o_id_end: W(32); c = C[s.p]; goto ended;
        o_id_rp: W(32); goto closed;
        o_id_op: W(32); W(48); goto operand;
        o_id_rpsemi: W(32); W(47); W(51); goto stmt;
        o_id_rprp: W(32); W(47); goto closed;
        o_id_rplk: W(32); W(47); W(15); goto stmt;
        o_int_end: W(33); c = C[s.p]; goto ended;
        o_int_rp: W(33); goto closed;
        o_int_op: W(33); W(48); goto operand;
        o_int_rpsemi: W(33); W(47); W(51); goto stmt;
        o_int_rprp: W(33); W(47); goto closed;
        o_int_rplk: W(33); W(47); W(15); goto stmt;
        o_mem_end: W(32); W(42); W(43); c = C[s.p]; goto ended;
        o_mem_rp: W(32); W(42); W(43); goto closed;
        o_mem_op: W(32); W(42); W(43); W(48); goto operand;
        o_mem2_end: W(32); W(42); W(43); W(42); W(43); c = C[s.p]; goto ended;
        o_mem2_op: W(32); W(42); W(43); W(42); W(43); W(48); goto operand;
        o_call: W(29); W(30); goto operand;
        o_call0: W(29); W(30); W(31); goto oper;
        o_cast: W(35); goto decl;
        o_paren: W(36); goto operand;
        o_unary: W(34); goto operand;
        o_index: W(32); W(44); goto operand;
    }
closed:
    {
        const uint8_t ctl = CTL[s.p];
        const uint8_t cast = X[s.p + 1u] / 40u == S_OPD;
        W(47);
        if (ctl != 0u) { goto stmt; }
        if (cast != 0u) { goto operand; }
        goto oper;
    }
o_gen:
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
ended:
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

static inline __attribute__((always_inline)) S arm_r_impl(S s, const bool fs)
{
    uint8_t c, c1;
    static const void* const ot[O_COUNT] = {&&o_gen, &&o_id_end, &&o_id_rp, &&o_id_op, &&o_id_rpsemi, &&o_id_rprp, &&o_int_end, &&o_int_rp, &&o_int_op, &&o_int_rpsemi, &&o_int_rprp, &&o_mem_end, &&o_mem_rp, &&o_mem_op,
            &&o_mem2_end, &&o_mem2_op, &&o_call, &&o_call0, &&o_cast, &&o_paren, &&o_unary, &&o_index, &&o_id_rplk, &&o_int_rplk};
    static const void* const stab[T_COUNT] = {&&s_gen, &&s_ident_set_int, &&s_ident_set_id, &&s_ident_set, &&s_mem_set, &&s_call, &&s_decl_tt, &&s_decl_tp, &&s_if, &&s_ifnot, &&s_close, &&s_close2, &&s_ret, &&s_ret_int, &&s_ret_id, &&s_type, &&s_assert0,
            &&s_break, &&s_ifid_op, &&s_ifmem_op, &&s_closeelse, &&s_mem2_set};
    goto stmt;
stmt:
    if (s.p >= n) { return s; }
    if (fs)
    {
        goto *stab[TS[s.p]];
        s_ident_set_int: W(3); W(4); W(5); W(6); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        s_ident_set_id: W(3); W(4); W(5); W(6); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        s_ident_set: W(32); W(49); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        s_mem_set: W(32); W(42); W(43); W(49); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        s_mem2_set: W(32); W(42); W(43); W(42); W(43); W(49); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        s_call: W(29); W(30); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        s_decl_tt: W(7); W(26); goto oper;
        s_decl_tp: W(7); W(27); W(26); goto oper;
        s_type: W(13); goto decl;
        s_if: W(9); W(10); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        s_ifnot: W(9); W(10); W(34); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        s_ifid_op: W(9); W(10); W(32); W(48); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        s_ifmem_op: W(9); W(10); W(32); W(42); W(43); W(48); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        s_close: W(8); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        s_close2: W(8); W(8); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        s_closeelse: W(8); W(16); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        s_ret: W(11); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        s_ret_int: W(11); W(33); W(51); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        s_ret_id: W(11); W(32); W(51); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        s_break: W(19); W(51); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        s_assert0: W(36); W(35); W(39); W(47); W(36); W(33); W(47); W(47); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        s_gen:;
    }
    c = C[s.p];
    if (c == IDENT)
    {
        c1 = C[s.p + 1u];
        if (c1 == COLON) { W(1); W(2); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0); }
        if (c1 == ASG && C[s.p + 3u] == SEMI && (C[s.p + 2u] == INT || C[s.p + 2u] == IDENT)) { W(3); W(4); W(5); W(6); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0); }
        if (c1 == IDENT || (c1 == STAR && X[s.p + 2u] / 40u == S_DECL)) { W(7); goto decl; }
        goto operand;
    }
    if (c == RK) { W(8); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0); }
    if (((c - IF) & ~1) == 0) { W(9); if (C[s.p] == LP) { W(10); } do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0); }
    if (c == LP) { goto operand; }
    if (c == RETURN) { W(11); if (C[s.p] == SEMI) { W(12); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0); } do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0); }
    switch (c)
    {
        case TYPE: W(13); goto decl;
        case SEMI: W(14); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        case LK: W(15); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        case ELSE: W(16); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        case FOR: W(17); if (C[s.p] == LP) { W(18); } do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        case BREAK: W(19); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        case CONTINUE: W(20); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        case DO: W(21); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        case SWITCH: W(22); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        case CASE: W(23); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        case DEFAULT: W(24); goto oper;
        case GOTO: W(25); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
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
    {
        goto *ot[OS[s.p]];
        o_id_end: W(32); c = C[s.p]; goto ended;
        o_id_rp: W(32); goto closed;
        o_id_op: W(32); W(48); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        o_id_rpsemi: W(32); W(47); W(51); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        o_id_rprp: W(32); W(47); goto closed;
        o_id_rplk: W(32); W(47); W(15); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        o_int_end: W(33); c = C[s.p]; goto ended;
        o_int_rp: W(33); goto closed;
        o_int_op: W(33); W(48); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        o_int_rpsemi: W(33); W(47); W(51); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        o_int_rprp: W(33); W(47); goto closed;
        o_int_rplk: W(33); W(47); W(15); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0);
        o_mem_end: W(32); W(42); W(43); c = C[s.p]; goto ended;
        o_mem_rp: W(32); W(42); W(43); goto closed;
        o_mem_op: W(32); W(42); W(43); W(48); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        o_mem2_end: W(32); W(42); W(43); W(42); W(43); c = C[s.p]; goto ended;
        o_mem2_op: W(32); W(42); W(43); W(42); W(43); W(48); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        o_call: W(29); W(30); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        o_call0: W(29); W(30); W(31); goto oper;
        o_cast: W(35); goto decl;
        o_paren: W(36); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        o_unary: W(34); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        o_index: W(32); W(44); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
    }
closed:
    {
        const uint8_t ctl = CTL[s.p];
        const uint8_t cast = X[s.p + 1u] / 40u == S_OPD;
        W(47);
        if (ctl != 0u) { goto stmt; }
        if (cast != 0u) { do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0); }
        goto oper;
    }
o_gen:
    c = C[s.p];
    if (c == IDENT)
    {
        c1 = C[s.p + 1u];
        if (c1 == LP) { W(29); W(30); if (C[s.p] == RP) { W(31); goto oper; } do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0); }
        W(32);
        goto oper;
    }
    if (c == INT) { W(33); goto oper; }
    if (is_unary[c] != 0u) { W(34); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0); }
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
        case SIZEOF: W(38); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
        case TYPE: W(39); goto decl;
        case LK: W(40); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0);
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
            if (c == LB) { W(44); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0); }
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
        if (op == 1u) { W(48); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0); }
        if (op == 2u) { W(49); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0); }
        W(50);
        goto operand;
    }
ended:
    // The caller looks at the token that ended the expression again.
    if (c == SEMI) { W(51); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0); }
    if (c == COMMA) { W(52); if (X[s.p] / 40u == S_DECL) { goto decl; } do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0); }
    if (c == RB) { W(53); goto oper; }
    if (c == COLON) { const uint8_t st = X[s.p + 1u] / 40u; W(54); if (st == S_STMT) { do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0); } do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); goto *ot[OS[s.p]]; } while (0); }
    if (c == RK) { W(55); do { if (s.p >= n) { return s; } __asm__ volatile("" : "+r"(s.p)); if (fs) { goto *stab[TS[s.p]]; } goto stmt; } while (0); }
    if (c == IDENT || c == INT || c == LIT) { goto operand; }
    W(56);
    goto stmt;
}

static __attribute__((noinline)) S arm_g(S s) { return arm_g_impl(s, false); }
static __attribute__((noinline)) S arm_G(S s) { return arm_g_impl(s, true); }
static __attribute__((noinline)) S arm_r(S s) { return arm_r_impl(s, false); }
static __attribute__((noinline)) S arm_R(S s) { return arm_r_impl(s, true); }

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

// Fused symbols: the token stream rewritten by greedy pair merges (each the most frequent adjacent pair of its round), one stub a
// symbol: the handlers of its tokens called in turn, then the next symbol's stub. rbx walks the symbols, r12 holds the stubs.
#define MAX_SYM 1200u
static uint16_t* Y;            // symbol stream
static uint32_t yn;
static uint16_t sym_a[MAX_SYM], sym_b[MAX_SYM];
static uint32_t n_sym = 160u;
static const uint8_t* stub[MAX_SYM + 1u];

static uint32_t sym_flat(uint32_t s, uint8_t* out)
{
    uint32_t r = 1u;
    if (s < 160u)
    {
        out[0] = (uint8_t)s;
    }
    else
    {
        const uint32_t l = sym_flat(sym_a[s], out);
        r = l + sym_flat(sym_b[s], out + l);
    }
    return r;
}

// RESTRICT=1: a symbol may end a statement (`;` `{` `}`) but never go past it. 2: it must also start at an operand, never with an
// operator or a closing parenthesis. 3: only symbols that go past a statement's end or a control clause are allowed. 0: any.
static bool may_fuse(uint32_t a, uint32_t c)
{
    static int r = -1;
    if (r < 0) { r = getenv("RESTRICT") != NULL ? atoi(getenv("RESTRICT")) : 0; }
    uint8_t f[256];
    const uint32_t la = sym_flat(a, f);
    const uint32_t l = la + sym_flat(c, f + la);
    bool crosses = false;
    for (uint32_t i = 0u; i + 1u < l; i += 1u)
    {
        const uint32_t k = f[i] % 40u;
        crosses |= k == SEMI || k == LK || k == RK || (f[i + 1u] / 40u == S_STMT);
    }
    const uint32_t st = f[0] / 40u;
    return r == 0 || (r == 1 && !crosses) || (r == 2 && !crosses && st != S_OPR) || (r == 3 && (crosses || f[l - 1u] % 40u == SEMI || f[l - 1u] % 40u == LK || f[l - 1u] % 40u == RP));
}

// Merges learned on the stream of `train` (tab-free) and replayed in order on ours; fb: function starts, never crossed.
static void fuse(const uint8_t* tx, uint32_t tn, const uint8_t* tb, uint32_t merges, const uint8_t* fb, uint32_t max_len)
{
    uint16_t* t = malloc((size_t)(tn + 1u) * 2u);
    uint8_t* b = malloc(tn + 1u);
    for (uint32_t i = 0u; i < tn; i += 1u) { t[i] = tx[i]; b[i] = tb[i]; }
    Y = malloc((size_t)(n + 2u) * 2u);
    uint8_t* yb = malloc(n + 1u);
    for (uint32_t i = 0u; i < n; i += 1u) { Y[i] = X[i]; yb[i] = fb[i]; }
    yn = n;
    static uint32_t len[MAX_SYM];
    for (uint32_t i = 0u; i < 160u; i += 1u) { len[i] = 1u; }
    uint32_t* const cnt = malloc((size_t)MAX_SYM * MAX_SYM * 4u);
    // MERGES=file: replay a learned list instead of learning; SAVE=file: write the list.
    static uint16_t given[MAX_SYM][2];
    uint32_t n_given = 0u;
    if (getenv("MERGES") != NULL)
    {
        FILE* const f = fopen(getenv("MERGES"), "r");
        if (f == NULL) { exit(4); }
        unsigned ga = 0u, gb = 0u;
        while (n_given < merges && fscanf(f, "%u %u", &ga, &gb) == 2) { given[n_given][0] = (uint16_t)ga; given[n_given][1] = (uint16_t)gb; n_given += 1u; }
        fclose(f);
        merges = n_given;
        tn = 0u;
    }
    for (uint32_t m = 0u; m < merges; m += 1u)
    {
        if (n_given == 0u) { memset(cnt, 0, (size_t)MAX_SYM * MAX_SYM * 4u); }
        uint32_t best = 0u, ba = 0u, bb = 0u;
        if (n_given != 0u) { best = 8u; ba = given[m][0]; bb = given[m][1]; }
        for (uint32_t i = 0u; i + 1u < tn; i += 1u)
        {
            if (b[i + 1u] == 0u && len[t[i]] + len[t[i + 1u]] <= max_len && may_fuse(t[i], t[i + 1u]))
            {
                uint32_t* const c = &cnt[(size_t)t[i] * MAX_SYM + t[i + 1u]];
                *c += 1u;
                if (*c > best) { best = *c; ba = t[i]; bb = t[i + 1u]; }
            }
        }
        if (best < 8u) { break; }
        const uint32_t s = n_sym++;
        sym_a[s] = (uint16_t)ba;
        sym_b[s] = (uint16_t)bb;
        len[s] = len[ba] + len[bb];
        for (uint32_t pass = 0u; pass < 2u; pass += 1u)
        {
            uint16_t* const q = pass == 0u ? t : Y;
            uint8_t* const qb = pass == 0u ? b : yb;
            const uint32_t qn = pass == 0u ? tn : yn;
            uint32_t w = 0u;
            for (uint32_t i = 0u; i < qn; w += 1u)
            {
                const bool hit = i + 1u < qn && q[i] == ba && q[i + 1u] == bb && qb[i + 1u] == 0u;
                qb[w] = qb[i];
                q[w] = hit ? (uint16_t)s : q[i];
                i += hit ? 2u : 1u;
            }
            if (pass == 0u) { tn = w; } else { yn = w; }
        }
    }
    free(cnt);
    if (getenv("SAVE") != NULL)
    {
        FILE* const f = fopen(getenv("SAVE"), "w");
        for (uint32_t i = 160u; i < n_sym; i += 1u) { fprintf(f, "%u %u\n", sym_a[i], sym_b[i]); }
        fclose(f);
    }
    Y[yn] = MAX_SYM;
}

// P[t]: the longest learned symbol that starts at t (its number), or 0 for none of two tokens or more.
static void longest_make(uint32_t max_len)
{
    P = calloc(n + 1u, 2u);
    enum { HN = 1u << 14 };
    static uint64_t key[HN];
    static uint16_t val[HN];
    for (uint32_t i = 160u; i < n_sym; i += 1u)
    {
        uint8_t f[256];
        const uint32_t l = sym_flat(i, f);
        uint64_t h = 1469598103934665603u;
        for (uint32_t j = 0u; j < l; j += 1u) { h = (h ^ f[j]) * 1099511628211u; }
        uint32_t at = (uint32_t)(h >> 40) & (HN - 1u);
        while (key[at] != 0u && key[at] != h) { at = (at + 1u) & (HN - 1u); }
        key[at] = h;
        val[at] = (uint16_t)(i - 159u);
    }
    for (uint32_t t = 0u; t < n; t += 1u)
    {
        uint64_t h = 1469598103934665603u;
        for (uint32_t j = 0u; j < max_len && t + j < n && (j == 0u || FB[t + j] == 0u); j += 1u)
        {
            h = (h ^ X[t + j]) * 1099511628211u;
            uint32_t at = (uint32_t)(h >> 40) & (HN - 1u);
            while (key[at] != 0u && key[at] != h) { at = (at + 1u) & (HN - 1u); }
            if (key[at] == h) { P[t] = val[at]; }
        }
    }
}

static S stub_run(S s, const void* const* tab, const uint16_t* y);
// regcall state: rax rcx rdx rdi. rbx and r12 are saved here.
__asm__(".text\n.p2align 4\nstub_run_asm:\n push %rbx\n push %r12\n push %rbp\n mov %r8, %rbx\n mov %rsi, %r12\n movzwl (%rbx), %esi\n add $2, %rbx\n jmp *(%r12,%rsi,8)\n"
        ".globl stub_end\nstub_end:\n pop %rbp\n pop %r12\n pop %rbx\n ret\n");
extern const uint8_t stub_end[];
extern S __attribute__((regcall)) stub_run_asm(S s, const void* const* tab, const uint16_t* y) __asm__("stub_run_asm");
static S stub_run(S s, const void* const* tab, const uint16_t* y)
{
    return stub_run_asm(s, tab, y);
}

static void stubs_make(void)
{
    const size_t bytes = (size_t)1u << 20;
    void* const want = (void*)(((uintptr_t)r_0_0 & ~UINT64_C(0x3fffff)) - (bytes + (UINT64_C(1) << 24)));
    uint8_t* w = mmap(want, bytes, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    for (uint32_t s = 0u; s < n_sym; s += 1u)
    {
        uint8_t flat[256];
        const uint32_t l = sym_flat(s, flat);
        w = (uint8_t*)(((uintptr_t)w + 15u) & ~(uintptr_t)15u);
        stub[s] = w;
        for (uint32_t i = 0u; i < l; i += 1u)
        {
            const int32_t rel = (int32_t)((intptr_t)ret_tab[flat[i]] - (intptr_t)(w + 5u));
            *w = 0xe8;
            memcpy(w + 1u, &rel, 4u);
            w += 5u;
        }
        static const uint8_t tail[] = {0x0f, 0xb7, 0x33, 0x48, 0x83, 0xc3, 0x02, 0x41, 0xff, 0x24, 0xf4}; // movzwl (%rbx),%esi; add $2,%rbx; jmp *(%r12,%rsi,8)
        memcpy(w, tail, sizeof(tail));
        w += sizeof(tail);
    }
    stub[MAX_SYM] = stub_end;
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

static uint64_t REDSUM;
// Turns a trace's body tokens into (state, class), reductions and the semantic bit, appended at `at`.
static uint32_t stream_make(const Rec* rp, int sem, uint32_t at, uint8_t* C_, uint8_t* X_, uint8_t* RED_, uint8_t* SEM_, uint8_t* CTL_, uint8_t* FB_, uint32_t* D_)
{
    const Rec r = *rp;
    uint32_t n_ = at;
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
        for (uint32_t i = 0u; i < fn->tok_count; i += 1u, n_ += 1u)
        {
            const uint8_t c = class_of(t[i].kind);
            C_[n_] = c;
            X_[n_] = (uint8_t)(st * 40u + c);
            FB_[n_] = i == 0u;
            D_[n_] = t[i].data;
            rng ^= rng << 13;
            rng ^= rng >> 7;
            rng ^= rng << 17;
            const uint32_t h = (t[i].data * 2654435761u) >> 16;
            SEM_[n_] = sem == 0 ? 0u : sem == 1 ? (uint8_t)(c == IDENT && (h & 3u) == 0u) : (uint8_t)((rng >> 20) % 100u < 21u);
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
                    CTL_[n_] = pst[pp] == 1u;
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
            RED_[n_] = (uint8_t)(red < 7u ? red : 7u);
            redsum += RED_[n_];
            st = ns;
        }
    }
    REDSUM = redsum;
    return n_;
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
    FB = calloc(cap, 1u);
    D = calloc(cap, 4u);
    for (uint32_t i = 0u; i < 8192u; i += 1u)
    {
        binds[i] = i * UINT64_C(0x9E3779B97F4A7C15);
    }
    n = stream_make(&r, sem, 0u, C, X, RED, SEM, CTL, FB, D);
    const uint64_t redsum = REDSUM;
    if (getenv("LIMIT") != NULL)
    {
        uint32_t lim = (uint32_t)atoi(getenv("LIMIT"));
        const uint32_t from = getenv("FROM") != NULL ? (uint32_t)atoi(getenv("FROM")) : 0u;
        memmove(X, X + from, n - from);
        memmove(C, C + from, n - from);
        memmove(RED, RED + from, n - from);
        memmove(SEM, SEM + from, n - from);
        memmove(CTL, CTL + from, n - from);
        memmove(FB, FB + from, n - from);
        memmove(D, D + from, (size_t)(n - from) * 4u);
        n = lim < n - from ? lim : n - from;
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
    syms_make();
    if (getenv("HIST") != NULL)
    {
        uint32_t ho[O_COUNT] = {0}, ht[T_COUNT] = {0}, no = 0u, nt = 0u;
        for (uint32_t t = 0u; t < n; t += 1u) { if (X[t] / 40u == S_OPD) { ho[OS[t]] += 1u; no += 1u; } if (X[t] / 40u == S_STMT) { ht[TS[t]] += 1u; nt += 1u; } }
        printf("operand starts %u, statement starts %u of %u tokens\n  operand symbols:", no, nt, n);
        for (uint32_t t = 0u; t < O_COUNT; t += 1u) { printf(" %u:%.1f%%", t, 100.0 * ho[t] / no); }
        printf("\n  statement symbols:");
        for (uint32_t t = 0u; t < T_COUNT; t += 1u) { printf(" %u:%.1f%%", t, 100.0 * ht[t] / nt); }
        printf("\n");
    }
    if (arm == 'f' || arm == 'h')
    {
        const uint32_t merges = chunk;
        const uint32_t ml = getenv("MAXLEN") != NULL ? (uint32_t)atoi(getenv("MAXLEN")) : 12u;
        // TRAIN=a.wfr,b.wfr: the pairs are learned on those traces only; without it, on this one.
        if (getenv("TRAIN") != NULL)
        {
            static char list[4096];
            snprintf(list, sizeof(list), "%s", getenv("TRAIN"));
            uint8_t* tx = NULL;
            uint8_t* tb = NULL;
            uint32_t tn = 0u;
            for (char* f = strtok(list, ","); f != NULL; f = strtok(NULL, ","))
            {
                const Rec q = rec_load(f);
                const size_t room = (size_t)tn + q.h->n_toks + 4096u;
                uint8_t* const junk = calloc(room, 1u);
                uint32_t* const junk4 = calloc(room, 4u);
                tx = realloc(tx, room);
                tb = realloc(tb, room);
                tn = stream_make(&q, 0, tn, junk, tx, junk, junk, junk, tb, junk4);
                free(junk);
                free(junk4);
            }
            fuse(tx, tn, tb, merges, FB, ml);
        }
        else
        {
            fuse(X, n, FB, merges, FB, ml);
        }
        stubs_make();
        longest_make(ml);
        if (getenv("SYMS") != NULL)
        {
            static const char* const nm[] = {"ID", "INT", "LIT", "(", ")", "[", "]", "{", "}", ";", ",", ":", "?", "->", "=", "op=", "&&", "+", "*", "&", "bin", "cmp", "!", "++", "type", "sizeof", "return", "if", "while", "else", "for", "do", "break", "continue", "switch", "case", "default", "goto", "other"};
            uint32_t* const h = calloc(MAX_SYM + 1u, 4u);
            for (uint32_t i = 0u; i < yn; i += 1u) { h[Y[i]] += 1u; }
            for (uint32_t i = 160u; i < n_sym; i += 1u) { uint8_t f[256]; const uint32_t l = sym_flat(i, f); printf("%6u  %u.", h[i], f[0] / 40u); for (uint32_t j = 0u; j < l; j += 1u) { printf(" %s", nm[f[j] % 40u]); } printf("\n"); }
        }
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
        s = arm == 'a' ? arm_a(s) : arm == 'g' ? arm_g(s) : arm == 'G' ? arm_G(s) : arm == 'r' ? arm_r(s) : arm == 'R' ? arm_R(s) : arm == 'h' ? arm_h(s) : arm == 'b' ? arm_b(s) : arm == 'c' ? thr_tab[X[0]](s) : arm == 'f' ? stub_run(s, (const void* const*)stub, Y) : arm_d(s, chunk, ring_bytes, getenv("GEN") != NULL ? &gen : NULL);
        pmc_end(&p, c);
        printf("%s arm %c sem %d chunk %u fresh %d pass %d: cycles/token %.2f  insns/token %.1f  misses/token %.4f", strrchr(argv[1], '/') + 1, arm, sem, chunk, fresh, pass, (double)c[0] / n, (double)c[1] / n, (double)c[2] / n);
        if (raw0 != 0u) { printf("  raw0/token %.4f raw1/token %.4f", (double)c[raw1 != 0u ? 3 : 4] / n, (double)c[raw1 != 0u ? 4 : 5] / n); }
        if (arm == 'f') { printf("  symbols %u, dispatches/token %.3f, misses/dispatch %.3f", n_sym, (double)yn / n, (double)c[2] / yn); }
        if (gen != 0u) { printf("  generator %.2f tsc/token", (double)gen / n); }
        printf("  end %u %llx\n", (uint32_t)s.p - n, (unsigned long long)(s.a ^ s.b ^ s.mc));
    }
    return 0;
}
