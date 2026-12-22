// Predecoded expression evaluation (#4961): a data-parallel pass parses a batch of function bodies into operation words
// in postfix order, and wfx_expr runs them in place of wf_eval_expr's precedence climbing. The evaluator's own branches
// (what is the next token, does the pending operator reduce, is this the last one) are half of a one-pass compile's
// mispredicts; here they are fields of a word that is ready before the expression starts.
//
// The machine ops are exactly wf_eval_expr's: values, value stack, registers, labels and the cold helpers are the same,
// and everything around expressions (statements, declarations, calls) is the scalar code, which evaluates its
// subexpressions through the same words. An expression the parse does not cover goes to wf_eval_expr itself.
//
// Passes over the batch: planes (kinds to bits) -> typedefs (which `(name` opens a cast) -> grammar (which tokens are
// operands, prefix, infix, postfix; classes and binding keys) -> extents (where each operator's right side ends) ->
// ranks (postfix positions) -> words.

#define WFX_MAX_TOK 32768u
#define WFX_PAD 256u
#define WFX_MAX_FN 256u
#define WFX_INLINE static inline __attribute__((always_inline))
#define WFX_NOINLINE static __attribute__((noinline))

// Operations. A token has at most one node of its own (leaves, postfix operators, openers, the first half of `&&`, `||`
// and `?:`) and at most one that is emitted where its right operand ends.
enum WfxClass
{
    WFX_NONE = 0,
    WFX_ID,
    WFX_INT,
    WFX_ATOM,   // string, wide or floating constant, sizeof: the scalar atom
    WFX_DCALL,  // `name (`
    WFX_CLOSE,  // the closer of a call or an index: never run, keeps operands apart
    // One operand: the node before.
    WFX_ICALL,  // a call through a value
    WFX_XOPEN,  // `[`
    WFX_MEMB,
    WFX_POST,
    WFX_SCPUSH,
    WFX_QPUSH,
    WFX_CPUSH,
    WFX_SCRED,
    WFX_TRED,
    WFX_NEG,    // - ~ +
    WFX_LNOT,
    WFX_DEREF,
    WFX_ADDR,
    WFX_PRE,
    WFX_CAST,
    WFX_SIZEOF, // sizeof's operand is never run
    // Two operands.
    WFX_ASG,
    WFX_CASG,
    WFX_ALU,
    WFX_CMP,
    WFX_SHIFT,
    WFX_DIV,
    WFX_COUNT,
};
#define WFX_FIRST_OPERAND WFX_ICALL
#define WFX_FIRST_REDUCER WFX_SCRED
#define WFX_FIRST_INFIX WFX_ASG

// An operation word: token (16) | operation (8) | flags (8) | left leaf token (16) | right leaf token (16).
#define WFX_F_NEXT_SHIFT 24u // ranks from this operation to the next one, less one (0 to 2): the leaves the next one takes
#define WFX_F_PUSH (1u << 26) // the value so far is the left operand of an operator still to come
#define WFX_F_ROOT (1u << 27) // the expression's last operation
#define WFX_F_CHAIN (1u << 28) // && after && at one level: one label serves both
#define WFX_F_DST (1u << 29)  // ?: that is the whole expression; && or || that decides a whole condition
#define WFX_F_TAKEN (1u << 30) // a leaf that the next operation reads itself

enum WfbPlane
{
    WFB_PA_ID = 0, WFB_PA_LP, WFB_PA_RP, WFB_PA_VAL, WFB_PA_TK, WFB_PA_BR, WFB_PA_SM, WFB_PA_CM,
    WFB_PB_ST = 8, WFB_PB_AM, WFB_PB_PO, WFB_PB_INC, WFB_PB_IX, WFB_PB_EQ, WFB_PB_MB, WFB_PB_CT,
    WFB_PC_LK = 16, WFB_PC_RK, WFB_PC_QC, WFB_PC_SZ, WFB_PC_SC, WFB_PC_CDG, WFB_PC_RET, WFB_PC_FOR,
    WFB_PD_LB = 24, WFB_PD_RARE, WFB_PD_LIT, WFB_PD_STR, WFB_PD_KW, WFB_PD_STORE,
};

typedef struct WfbPlanes
{
    uint64_t w[32];
} WfbPlanes;

typedef struct WfxFn
{
    uint32_t s; // token of the opening brace, batch-relative
    uint32_t e; // token of the closing brace
    uint32_t bad;
} WfxFn;

typedef struct WfxCtx
{
    uint32_t t0; // tile token of batch token 0, a multiple of 64
    uint32_t n;  // tokens, a multiple of 64
    uint32_t nn;
    uint32_t longs;
    uint32_t nrd;
    uint32_t now;
    uint32_t nlf;
    uint32_t ncal;
    uint32_t ntm;
    uint32_t nsc;
    uint32_t nquo;
    uint32_t ncw;
    const uint8_t* pdep;
    const uint32_t* data;
    uint8_t* mins[6];

    uint8_t kind_pad[64] __attribute__((aligned(64)));
    uint8_t kind[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint64_t live[WFX_MAX_TOK / 64u + 8u] __attribute__((aligned(64)));
    uint64_t tdm[WFX_MAX_TOK / 64u + 8u] __attribute__((aligned(64)));
    uint64_t badw[WFX_MAX_TOK / 64u + 8u] __attribute__((aligned(64)));
    uint64_t start[WFX_MAX_TOK / 64u + 8u] __attribute__((aligned(64)));  // tokens an expression may start at
    uint64_t gp[WFX_MAX_TOK / 64u + 8u] __attribute__((aligned(64)));     // parens that only group
    uint64_t cw[WFX_MAX_TOK / 64u + 8u] __attribute__((aligned(64)));     // comma operators inside them
    WfbPlanes pl[WFX_MAX_TOK / 64u + 2u] __attribute__((aligned(64)));
    uint8_t depth[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint8_t lbp[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint8_t rbp[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint8_t ocls[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint8_t rcls[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint8_t off[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint8_t minb[5][WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint16_t base[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64))); // rank of a token's own node
    uint16_t rk[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));   // rank of a token's other node
    uint16_t rd[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint16_t re[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint16_t ow[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint16_t lf[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint16_t cal[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint16_t cand[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint16_t tm[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint16_t sc[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint16_t quo[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));
    uint32_t rec_pad[16] __attribute__((aligned(64)));
    uint32_t rec[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64))); // by rank: token | class << 16
    uint8_t rcl[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));   // by rank: class
    uint16_t push[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64))); // by rank, first node of a compound right operand: its operator
    uint64_t op_pad[8] __attribute__((aligned(64)));
    uint64_t op[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64)));  // by rank: operation words
    uint16_t end[WFX_MAX_TOK + WFX_PAD] __attribute__((aligned(64))); // by rank, for the last operation: the token after
    WfxFn fn[WFX_MAX_FN];
} WfxCtx;

static WfxCtx* wfx_g;

static const uint8_t wfb_ta[128] __attribute__((aligned(64))) = {
    [WF_TOK_IDENT] = 1u << 0,
    [WF_TOK_LPAREN] = 1u << 1,
    [WF_TOK_RPAREN] = 1u << 2,
    [WF_TOK_INT ... WF_TOK_SPELL] = 1u << 3,
    [WF_TOK_RBRACKET] = 1u << 3,
    [WF_TOK_KW_FLOAT128 ... WF_TOK_KW_RESTRICT] = 1u << 4,
    [WF_TOK_KW_BOOL ... WF_TOK_KW_REGISTER] = 1u << 4,
    [WF_TOK_KW_INT128 ... WF_TOK_KW_TYPEOF] = 1u << 4,
    [WF_TOK_LBRACE ... WF_TOK_RBRACE] = 1u << 5,
    [WF_TOK_KW_ELSE] = 1u << 5,
    [WF_TOK_KW_DO] = 1u << 5,
    [WF_TOK_SEMI] = 1u << 6,
    [WF_TOK_COMMA] = 1u << 7,
};

static const uint8_t wfb_tb[128] __attribute__((aligned(64))) = {
    [WF_TOK_STAR] = 1u << 0,
    [WF_TOK_AMP] = 1u << 1,
    [WF_TOK_PLUS ... WF_TOK_MINUS] = 1u << 1,
    [WF_TOK_BITNOT] = 1u << 2,
    [WF_TOK_LNOT] = 1u << 2,
    [WF_TOK_DEC ... WF_TOK_INC] = 1u << 3,
    [WF_TOK_ADD_ASSIGN ... WF_TOK_BITXOR] = 1u << 4,
    [WF_TOK_EQ ... WF_TOK_SHR] = 1u << 4,
    [WF_TOK_SLASH ... WF_TOK_PERCENT] = 1u << 4,
    [WF_TOK_ASSIGN] = 1u << 5,
    [WF_TOK_DOT ... WF_TOK_ARROW] = 1u << 6,
    [WF_TOK_KW_IF] = 1u << 7,
    [WF_TOK_KW_WHILE] = 1u << 7,
    [WF_TOK_KW_FOR] = 1u << 7,
    [WF_TOK_KW_SWITCH] = 1u << 7,
};

static const uint8_t wfb_tc[128] __attribute__((aligned(64))) = {
    [WF_TOK_LBRACKET] = 1u << 0,
    [WF_TOK_RBRACKET] = 1u << 1,
    [WF_TOK_COLON ... WF_TOK_QUESTION] = 1u << 2,
    [WF_TOK_KW_SIZEOF] = 1u << 3,
    [WF_TOK_LOR ... WF_TOK_LAND] = 1u << 4,
    [WF_TOK_KW_CASE ... WF_TOK_KW_DEFAULT] = 1u << 5,
    [WF_TOK_KW_GOTO] = 1u << 5,
    [WF_TOK_KW_RETURN] = 1u << 6,
    [WF_TOK_KW_FOR] = 1u << 7,
};

// RARE: kinds whose functions keep the scalar evaluator.
static const uint8_t wfb_td[128] __attribute__((aligned(64))) = {
    [WF_TOK_LBRACE] = 1u << 0,
    [WF_TOK_SPELL] = 1u << 1,
    [WF_TOK_KW_FLOAT128] = 1u << 1,
    [WF_TOK_KW_ALIGNOF ... WF_TOK_KW_BUILTIN_BSWAP64] = 1u << 1,
    [WF_TOK_STR] = (1u << 2) | (1u << 3),
    [WF_TOK_INT64 ... WF_TOK_FLOAT] = 1u << 2,
};

enum WfbGroup
{
    WFB_G_NONE = 0, WFB_G_ID, WFB_G_INT, WFB_G_LIT, WFB_G_RP, WFB_G_RK, WFB_G_LB, WFB_G_SEMI, WFB_G_RB, WFB_G_COMMA, WFB_G_COLON,
    WFB_G_QUEST, WFB_G_BNOT, WFB_G_LNOT, WFB_G_EQ, WFB_G_OPASG, WFB_G_LOR, WFB_G_LAND, WFB_G_BOR, WFB_G_BXOR, WFB_G_AMP, WFB_G_EQNE,
    WFB_G_REL, WFB_G_SHIFT, WFB_G_PLUS, WFB_G_STAR, WFB_G_DIVMOD, WFB_G_INC, WFB_G_SIZEOF, WFB_G_LP, WFB_G_LK,
};

static const uint8_t wfb_tg[128] __attribute__((aligned(64))) = {
    [WF_TOK_IDENT] = WFB_G_ID,
    [WF_TOK_INT] = WFB_G_INT,
    [WF_TOK_CHAR] = WFB_G_INT,
    [WF_TOK_STR] = WFB_G_LIT,
    [WF_TOK_INT64 ... WF_TOK_FLOAT] = WFB_G_LIT,
    [WF_TOK_RPAREN] = WFB_G_RP,
    [WF_TOK_LBRACE] = WFB_G_LB,
    [WF_TOK_RBRACE] = WFB_G_RB,
    [WF_TOK_RBRACKET] = WFB_G_RK,
    [WF_TOK_SEMI] = WFB_G_SEMI,
    [WF_TOK_COMMA] = WFB_G_COMMA,
    [WF_TOK_COLON] = WFB_G_COLON,
    [WF_TOK_QUESTION] = WFB_G_QUEST,
    [WF_TOK_BITNOT] = WFB_G_BNOT,
    [WF_TOK_ASSIGN] = WFB_G_EQ,
    [WF_TOK_ADD_ASSIGN ... WF_TOK_SHR_ASSIGN] = WFB_G_OPASG,
    [WF_TOK_LOR] = WFB_G_LOR,
    [WF_TOK_LAND] = WFB_G_LAND,
    [WF_TOK_BITOR] = WFB_G_BOR,
    [WF_TOK_BITXOR] = WFB_G_BXOR,
    [WF_TOK_AMP] = WFB_G_AMP,
    [WF_TOK_EQ ... WF_TOK_NE] = WFB_G_EQNE,
    [WF_TOK_LT ... WF_TOK_GE] = WFB_G_REL,
    [WF_TOK_SHL ... WF_TOK_SHR] = WFB_G_SHIFT,
    [WF_TOK_PLUS ... WF_TOK_MINUS] = WFB_G_PLUS,
    [WF_TOK_STAR] = WFB_G_STAR,
    [WF_TOK_SLASH ... WF_TOK_PERCENT] = WFB_G_DIVMOD,
    [WF_TOK_LNOT] = WFB_G_LNOT,
    [WF_TOK_DEC ... WF_TOK_INC] = WFB_G_INC,
    [WF_TOK_KW_SIZEOF] = WFB_G_SIZEOF,
    [WF_TOK_LPAREN] = WFB_G_LP,
    [WF_TOK_LBRACKET] = WFB_G_LK,
};

// Tables by (group | context << 5). Contexts: 0 value or infix; 1 prefix, member, called parenthesis, sizeof expression;
// 2 cast parenthesis, call through a value; 3 no node.
#define WFB_X1(g) ((g) + 32)
#define WFB_X2(g) ((g) + 64)
#define WFB_X3(g) ((g) + 96)
static const uint8_t wfb_oc[128] __attribute__((aligned(64))) = {
    [WFB_G_ID] = WFX_ID,
    [WFB_X1(WFB_G_ID)] = WFX_MEMB,
    [WFB_G_INT] = WFX_INT,
    [WFB_G_LIT] = WFX_ATOM,
    [WFB_G_SIZEOF] = WFX_ATOM,
    [WFB_X1(WFB_G_SIZEOF)] = WFX_ATOM,
    [WFB_X1(WFB_G_LP)] = WFX_DCALL,
    [WFB_X2(WFB_G_LP)] = WFX_ICALL,
    [WFB_G_LK] = WFX_XOPEN,
    [WFB_G_RK] = WFX_CLOSE,
    [WFB_G_COLON] = WFX_CPUSH,
    [WFB_G_QUEST] = WFX_QPUSH,
    [WFB_G_LOR] = WFX_SCPUSH,
    [WFB_G_LAND] = WFX_SCPUSH,
    [WFB_G_INC] = WFX_POST,
};
static const uint8_t wfb_rc[128] __attribute__((aligned(64))) = {
    [WFB_X2(WFB_G_RP)] = WFX_CAST,
    [WFB_G_COLON] = WFX_TRED,
    [WFB_G_BNOT] = WFX_NEG,
    [WFB_X1(WFB_G_BNOT)] = WFX_NEG,
    [WFB_G_LNOT] = WFX_LNOT,
    [WFB_X1(WFB_G_LNOT)] = WFX_LNOT,
    [WFB_G_EQ] = WFX_ASG,
    [WFB_G_OPASG] = WFX_CASG,
    [WFB_G_LOR] = WFX_SCRED,
    [WFB_G_LAND] = WFX_SCRED,
    [WFB_G_BOR] = WFX_ALU,
    [WFB_G_BXOR] = WFX_ALU,
    [WFB_G_AMP] = WFX_ALU,
    [WFB_X1(WFB_G_AMP)] = WFX_ADDR,
    [WFB_G_EQNE] = WFX_CMP,
    [WFB_G_REL] = WFX_CMP,
    [WFB_G_SHIFT] = WFX_SHIFT,
    [WFB_G_PLUS] = WFX_ALU,
    [WFB_X1(WFB_G_PLUS)] = WFX_NEG,
    [WFB_G_STAR] = WFX_ALU,
    [WFB_X1(WFB_G_STAR)] = WFX_DEREF,
    [WFB_G_DIVMOD] = WFX_DIV,
    [WFB_X1(WFB_G_INC)] = WFX_PRE,
    [WFB_X1(WFB_G_SIZEOF)] = WFX_SIZEOF,
};
static const uint8_t wfb_lb[128] __attribute__((aligned(64))) = {
    [0 ... 127] = 255u,
    [WFB_G_RP] = 0u,
    [WFB_X1(WFB_G_RP)] = 0u,
    [WFB_X1(WFB_G_COMMA)] = 1u,
    [WFB_G_RK] = 0u,
    [WFB_G_LB] = 0u,
    [WFB_X1(WFB_G_LB)] = 0u,
    [WFB_X2(WFB_G_LB)] = 0u,
    [WFB_X3(WFB_G_LB)] = 0u,
    [WFB_G_SEMI] = 0u,
    [WFB_X1(WFB_G_SEMI)] = 0u,
    [WFB_X2(WFB_G_SEMI)] = 0u,
    [WFB_X3(WFB_G_SEMI)] = 0u,
    [WFB_G_RB] = 0u,
    [WFB_X1(WFB_G_RB)] = 0u,
    [WFB_X2(WFB_G_RB)] = 0u,
    [WFB_X3(WFB_G_RB)] = 0u,
    [WFB_G_COMMA] = 1u,
    [WFB_G_COLON] = 0u,
    [WFB_X1(WFB_G_COLON)] = 0u,
    [WFB_G_QUEST] = 3u,
    [WFB_G_EQ] = 2u,
    [WFB_G_OPASG] = 2u,
    [WFB_G_LOR] = 4u,
    [WFB_G_LAND] = 5u,
    [WFB_G_BOR] = 6u,
    [WFB_G_BXOR] = 7u,
    [WFB_G_AMP] = 8u,
    [WFB_G_EQNE] = 9u,
    [WFB_G_REL] = 10u,
    [WFB_G_SHIFT] = 11u,
    [WFB_G_PLUS] = 12u,
    [WFB_G_STAR] = 13u,
    [WFB_G_DIVMOD] = 13u,
};
// Added to depth * 16: openers look for their closer one level in; casts and conditionals' colons sit one level in themselves.
static const uint8_t wfb_rb[128] __attribute__((aligned(64))) = {
    [WFB_G_LP] = 17u, // a grouping paren stops at a comma inside it
    [WFB_X1(WFB_G_LP)] = 16u,
    [WFB_X2(WFB_G_LP)] = 16u,
    [WFB_X3(WFB_G_LP)] = 16u,
    [WFB_G_LK] = 16u,
    [WFB_G_COMMA] = 1u,
    [WFB_G_COLON] = 242u,
    [WFB_G_QUEST] = 16u,
    [WFB_G_BNOT] = 14u,
    [WFB_X1(WFB_G_BNOT)] = 14u,
    [WFB_G_LNOT] = 14u,
    [WFB_X1(WFB_G_LNOT)] = 14u,
    [WFB_G_EQ] = 1u,
    [WFB_X2(WFB_G_EQ)] = 1u,
    [WFB_G_OPASG] = 1u,
    [WFB_G_LOR] = 3u,
    [WFB_G_LAND] = 4u,
    [WFB_G_BOR] = 6u,
    [WFB_G_BXOR] = 7u,
    [WFB_G_AMP] = 8u,
    [WFB_X1(WFB_G_AMP)] = 14u,
    [WFB_G_EQNE] = 9u,
    [WFB_G_REL] = 10u,
    [WFB_G_SHIFT] = 11u,
    [WFB_G_PLUS] = 12u,
    [WFB_X1(WFB_G_PLUS)] = 14u,
    [WFB_G_STAR] = 13u,
    [WFB_X1(WFB_G_STAR)] = 14u,
    [WFB_G_DIVMOD] = 13u,
    [WFB_X1(WFB_G_INC)] = 14u,
    [WFB_X1(WFB_G_SIZEOF)] = 14u,
    [WFB_X2(WFB_G_RP)] = 254u,
};

static const uint8_t wfb_iota[64] __attribute__((aligned(64))) = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
    32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63};
static const uint8_t wfb_t8x8[64] __attribute__((aligned(64))) = {
    0, 8, 16, 24, 32, 40, 48, 56, 1, 9, 17, 25, 33, 41, 49, 57, 2, 10, 18, 26, 34, 42, 50, 58, 3, 11, 19, 27, 35, 43, 51, 59,
    4, 12, 20, 28, 36, 44, 52, 60, 5, 13, 21, 29, 37, 45, 53, 61, 6, 14, 22, 30, 38, 46, 54, 62, 7, 15, 23, 31, 39, 47, 55, 63};
static const uint8_t wfb_t8x8r[64] __attribute__((aligned(64))) = {
    56, 48, 40, 32, 24, 16, 8, 0, 57, 49, 41, 33, 25, 17, 9, 1, 58, 50, 42, 34, 26, 18, 10, 2, 59, 51, 43, 35, 27, 19, 11, 3,
    60, 52, 44, 36, 28, 20, 12, 4, 61, 53, 45, 37, 29, 21, 13, 5, 62, 54, 46, 38, 30, 22, 14, 6, 63, 55, 47, 39, 31, 23, 15, 7};

typedef unsigned long long WfbU64;

WFX_INLINE __m512i wfb_ld(const void* t)
{
    return _mm512_load_si512(t);
}

WFX_INLINE uint64_t wfb_scan(uint64_t m, uint64_t c, unsigned char* carry)
{
    WfbU64 s;
    *carry = _addcarry_u64(*carry, m, c, &s);
    return (uint64_t)s & ~c;
}

WFX_INLINE uint64_t wfb_span(uint64_t start, uint64_t end, unsigned char* borrow)
{
    WfbU64 s;
    *borrow = _subborrow_u64(*borrow, end, start, &s);
    return (uint64_t)s;
}

WFX_INLINE uint64_t wfb_prev(uint64_t m, uint64_t* carry)
{
    const uint64_t r = (m << 1) | *carry;
    *carry = m >> 63;
    return r;
}

WFX_INLINE __m512i wfb_scan8(__m512i v)
{
    const __m512i z = _mm512_setzero_si512();
    v = _mm512_add_epi8(v, _mm512_bslli_epi128(v, 1));
    v = _mm512_add_epi8(v, _mm512_bslli_epi128(v, 2));
    v = _mm512_add_epi8(v, _mm512_bslli_epi128(v, 4));
    v = _mm512_add_epi8(v, _mm512_bslli_epi128(v, 8));
    __m512i t = _mm512_shuffle_epi8(v, _mm512_set1_epi8(15));
    t = _mm512_alignr_epi64(t, z, 6);
    t = _mm512_add_epi8(t, _mm512_alignr_epi64(t, z, 6));
    t = _mm512_add_epi8(t, _mm512_alignr_epi64(t, z, 4));
    return _mm512_add_epi8(v, t);
}

WFX_INLINE uint32_t wfb_emit_pos(uint16_t* out, uint32_t n, uint64_t m, uint32_t base)
{
    const __m512i c = _mm512_maskz_compress_epi8((__mmask64)m, wfb_ld(wfb_iota));
    const __m512i b = _mm512_set1_epi16((short)base);
    const uint32_t cnt = (uint32_t)__builtin_popcountll(m);
    _mm512_storeu_si512((void*)(out + n), _mm512_add_epi16(_mm512_cvtepu8_epi16(_mm512_castsi512_si256(c)), b));
    if (BUSTER_UNLIKELY(cnt > 32u))
    {
        _mm512_storeu_si512((void*)(out + n + 32u), _mm512_add_epi16(_mm512_cvtepu8_epi16(_mm512_extracti64x4_epi64(c, 1)), b));
    }
    return n + cnt;
}

WFX_INLINE uint32_t wfb_emit_few(uint16_t* out, uint32_t n, uint64_t m, uint32_t base)
{
    const uint32_t cnt = (uint32_t)__builtin_popcountll(m);
    out[n] = (uint16_t)(base + (uint32_t)_tzcnt_u64(m));
    m = _blsr_u64(m);
    out[n + 1u] = (uint16_t)(base + (uint32_t)_tzcnt_u64(m));
    m = _blsr_u64(m);
    out[n + 2u] = (uint16_t)(base + (uint32_t)_tzcnt_u64(m));
    m = _blsr_u64(m);
    out[n + 3u] = (uint16_t)(base + (uint32_t)_tzcnt_u64(m));
    if (BUSTER_UNLIKELY(cnt > 4u))
    {
        uint32_t at = n + 4u;
        for (m = _blsr_u64(m); m != 0u; m = _blsr_u64(m))
        {
            out[at++] = (uint16_t)(base + (uint32_t)_tzcnt_u64(m));
        }
    }
    return n + cnt;
}

// Kinds into bit-planes; tokens outside the batch's bodies become kind 0.
WFX_NOINLINE void wfb_planes(WfxCtx* restrict b, const uint8_t* restrict tk)
{
    const uint32_t blocks = b->n >> 6;
    const __m512i rev = _mm512_add_epi8(_mm512_set1_epi64(0x0001020304050607ll), _mm512_set4_epi32(0x08080808, 0x08080808, 0, 0));
    const __m512i bits = _mm512_set1_epi64((long long)0x8040201008040201ull);
    const __m512i tr = wfb_ld(wfb_t8x8);
    const __m512i a0 = wfb_ld(wfb_ta);
    const __m512i a1 = wfb_ld(wfb_ta + 64);
    const __m512i b0 = wfb_ld(wfb_tb);
    const __m512i b1 = wfb_ld(wfb_tb + 64);
    const __m512i c0 = wfb_ld(wfb_tc);
    const __m512i c1 = wfb_ld(wfb_tc + 64);
    const __m512i d0 = wfb_ld(wfb_td);
    const __m512i d1 = wfb_ld(wfb_td + 64);
    for (uint32_t w = 0u; w < blocks; w += 1u)
    {
        const size_t p = (size_t)w << 6;
        const __m512i kk = _mm512_maskz_loadu_epi8((__mmask64)b->live[w], (const void*)(tk + p));
        _mm512_store_si512((void*)(b->kind + p), kk);
        const uint64_t high = (uint64_t)_mm512_movepi8_mask(kk);
        const __m512i k = _mm512_shuffle_epi8(kk, rev);
        uint64_t* const o = b->pl[w].w;
        _mm512_store_si512((void*)o, _mm512_permutexvar_epi8(tr, _mm512_gf2p8affine_epi64_epi8(bits, _mm512_permutex2var_epi8(a0, k, a1), 0)));
        _mm512_store_si512((void*)(o + 8), _mm512_permutexvar_epi8(tr, _mm512_gf2p8affine_epi64_epi8(bits, _mm512_permutex2var_epi8(b0, k, b1), 0)));
        _mm512_store_si512((void*)(o + 16), _mm512_permutexvar_epi8(tr, _mm512_gf2p8affine_epi64_epi8(bits, _mm512_permutex2var_epi8(c0, k, c1), 0)));
        _mm512_store_si512((void*)(o + 24), _mm512_permutexvar_epi8(tr, _mm512_gf2p8affine_epi64_epi8(bits, _mm512_permutex2var_epi8(d0, k, d1), 0)));
        b->badw[w] = high;
    }
    memset(&b->pl[blocks], 0, sizeof(WfbPlanes));
    memset(b->kind + b->n, 0, WFX_PAD);
}

#define WFB_NX(i) ((c->w[i] >> 1) | (d->w[i] << 63))

// Which `( ident` tokens name a type: the only identifiers the parse must look up.
WFX_NOINLINE void wfb_typedefs(WfxCtx* restrict b, const WfBind* restrict binds)
{
    const uint32_t blocks = b->n >> 6;
    uint32_t nc = 0u;
    uint64_t p_lp = 0u;
    for (uint32_t w = 0u; w < blocks; w += 1u)
    {
        const WfbPlanes* const c = &b->pl[w];
        const WfbPlanes* const d = &b->pl[w + 1u];
        const uint64_t m = c->w[WFB_PA_ID] & wfb_prev(c->w[WFB_PA_LP], &p_lp) & (WFB_NX(WFB_PA_RP) | WFB_NX(WFB_PB_ST) | WFB_NX(WFB_PA_TK) | WFB_NX(WFB_PA_LP));
        nc = wfb_emit_few(b->cand, nc, m, w << 6);
        b->tdm[w] = 0u;
    }
    b->tdm[blocks] = 0u;
    const uint32_t* const data = b->data;
    for (uint32_t i = 0u; i < nc; i += 1u)
    {
        const uint32_t p = b->cand[i];
        const uint32_t v = (uint32_t)binds[data[p]];
        b->tdm[p >> 6] |= (uint64_t)((v & 0x8fu) == (uint32_t)WF_SYM_TYPEDEF) << (p & 63u);
    }
}

typedef struct WfxGram
{
    uint64_t p_id, p_ct, p_for, p_fro, p_end, p_dsp, p_oe, p_mb, p_sz, p_str, p_cd, p_lab, p_goto, p_eq, p_cast, p_xs, p_cal;
    unsigned char c_ty, b_ty, c_ct, b_ct, c_ds, b_ds, c_dc, b_dc, c_sz, c_fd, b_fd, c_case, c_q;
} WfxGram;

// The expression grammar on 64-bit words, then classes and binding keys per token.
WFX_NOINLINE void wfx_grammar(WfxCtx* restrict b)
{
    const uint8_t* const kind = b->kind;
    const uint32_t blocks = b->n >> 6;
    WfxGram s;
    memset(&s, 0, sizeof(s));
    uint32_t nrd = 0u;
    uint32_t now = 0u;
    uint32_t ncal = 0u;
    uint32_t ntm = 0u;
    uint32_t nsc = 0u;
    uint32_t nquo = 0u;
    __m512i depth0 = _mm512_setzero_si512();
    for (uint32_t w = 0u; w < blocks; w += 1u)
    {
        const uint32_t p = w << 6;
        const WfbPlanes* const c = &b->pl[w];
        const WfbPlanes* const d = &b->pl[w + 1u];
        const uint64_t id = c->w[WFB_PA_ID];
        const uint64_t lp = c->w[WFB_PA_LP];
        const uint64_t rp = c->w[WFB_PA_RP];
        const uint64_t sm = c->w[WFB_PA_SM];
        const uint64_t br = c->w[WFB_PA_BR];
        const uint64_t cm = c->w[WFB_PA_CM];
        const uint64_t tk = c->w[WFB_PA_TK];
        const uint64_t st = c->w[WFB_PB_ST];
        const uint64_t eq = c->w[WFB_PB_EQ];
        const uint64_t lk = c->w[WFB_PC_LK];
        const uint64_t rk = c->w[WFB_PC_RK];
        const uint64_t qc = c->w[WFB_PC_QC];
        const uint64_t sz = c->w[WFB_PC_SZ];
        const uint64_t cdg = c->w[WFB_PC_CDG];
        const uint64_t lb = c->w[WFB_PD_LB];
        const __m512i pdv = _mm512_loadu_si512((const void*)(b->pdep + p));
        const uint64_t p0 = (uint64_t)_mm512_testn_epi8_mask(pdv, pdv);
        const uint64_t p1 = (uint64_t)_mm512_cmpeq_epi8_mask(pdv, _mm512_set1_epi8(1));
        const uint64_t term = sm | br;
        uint64_t bad = b->badw[w] | c->w[WFB_PD_RARE];

        // Type parens and control parens.
        const uint64_t cto = lp & wfb_prev(c->w[WFB_PB_CT], &s.p_ct);
        const uint64_t n_ty = WFB_NX(WFB_PA_TK) | (b->tdm[w] >> 1) | (b->tdm[w + 1u] << 63);
        const uint64_t tyo = lp & n_ty & ~(wfb_prev(id, &s.p_id) | cto);
        const uint64_t tyc = wfb_scan(tyo, ~rp, &s.c_ty) & rp;
        const uint64_t tyr = wfb_span(tyo, tyc, &s.b_ty) | tyc;
        const uint64_t rp0 = rp & p0 & ~tyr;
        const uint64_t ctc = wfb_scan(cto, ~rp0, &s.c_ct) & rp0;
        const uint64_t ctr = wfb_span(cto, ctc, &s.b_ct);
        bad |= lp & tyr & ~tyo;

        // Conditionals, labels, case and default colons, goto targets: rare enough for a branch.
        uint64_t tern = 0u;
        uint64_t quest = 0u;
        uint64_t stcol = 0u;
        uint64_t label = 0u;
        const uint64_t cd_prev = s.p_cd | s.p_lab | s.p_goto | (uint64_t)s.c_case | (uint64_t)s.c_q;
        if (BUSTER_UNLIKELY((qc | cdg | cd_prev | (d->w[WFB_PC_QC] & 1u)) != 0u))
        {
            const __m512i k = _mm512_load_si512((const void*)(kind + p));
            const uint64_t colon = qc & (uint64_t)_mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8(WF_TOK_COLON));
            const uint64_t casekw = cdg & (uint64_t)_mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8(WF_TOK_KW_CASE));
            const uint64_t defkw = cdg & (uint64_t)_mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8(WF_TOK_KW_DEFAULT));
            const uint64_t gotokw = cdg & ~(casekw | defkw);
            quest = qc & ~colon;
            const uint64_t defcol = wfb_prev(defkw, &s.p_cd) & colon;
            const uint64_t casecol = wfb_scan(casekw, ~colon, &s.c_case) & colon;
            const uint64_t before = (term << 1) | s.p_end | ((defcol | casecol) << 1);
            const uint64_t n_colon = (colon >> 1) | ((uint64_t)(kind[p + 64u] == WF_TOK_COLON) << 63);
            const uint64_t lab = id & n_colon & before;
            const uint64_t labcol = wfb_prev(lab, &s.p_lab);
            stcol = defcol | casecol | labcol;
            WfbU64 qsum;
            s.c_q = _addcarry_u64(s.c_q, quest, ~term, &qsum);
            tern = colon & (((uint64_t)qsum ^ ~term) | quest) & ~stcol;
            label = lab | (id & wfb_prev(gotokw, &s.p_goto));
            nquo = wfb_emit_few(b->quo, nquo, quest, p);
            bad |= quest & n_colon; // a ?: b
            bad |= colon & ~(tern | stcol);
        }

        // Declarations: declarators end at `=`, `;` or a top-level comma; what follows `=` is an expression.
        const uint64_t fro = lp & wfb_prev(c->w[WFB_PC_FOR], &s.p_for);
        const uint64_t beg = wfb_prev(term | ctc | stcol | fro, &s.p_end);
        const uint64_t dst = beg & (tk | (id & (WFB_NX(WFB_PA_ID) | WFB_NX(WFB_PB_ST) | WFB_NX(WFB_PA_TK))));
        const uint64_t dse = wfb_scan(dst, ~sm, &s.c_ds) & sm;
        const uint64_t dsm = wfb_span(dst, dse, &s.b_ds);
        uint64_t d0 = p0;
        if (BUSTER_UNLIKELY((fro | s.p_fro | (uint64_t)s.c_fd | (uint64_t)s.b_fd) != 0u))
        {
            // The declarators of `for (int i = 0, n = 5;` are separated one paren in.
            const uint64_t fdst = dst & wfb_prev(fro, &s.p_fro);
            const uint64_t fdse = wfb_scan(fdst, ~sm, &s.c_fd) & sm;
            d0 |= p1 & wfb_span(fdst, fdse, &s.b_fd);
        }
        const uint64_t dsp = cm & dsm & d0;
        const uint64_t dbg = dst | wfb_prev(dsp, &s.p_dsp);
        const uint64_t stop = eq | sm | dsp;
        const uint64_t stp = wfb_scan(dbg, ~stop, &s.c_dc);
        const uint64_t drg = wfb_span(dbg, stp, &s.b_dc);
        const uint64_t ini = stp & eq;
        bad |= lb & (dsm | wfb_prev(eq, &s.p_eq) | wfb_prev(tyc | lp, &s.p_cast)); // initializer lists, compound literals, ({

        // sizeof(type) is an operand that ends at its paren; sizeof expr a prefix operator.
        uint64_t sze = 0u;
        uint64_t szc = 0u;
        if (BUSTER_UNLIKELY((sz | s.p_sz | (uint64_t)s.c_sz) != 0u))
        {
            const uint64_t szo = tyo & wfb_prev(sz, &s.p_sz);
            szc = wfb_scan(szo, ~rp, &s.c_sz) & rp & ~drg;
            const uint64_t ty = tk | b->tdm[w];
            const uint64_t tyn = d->w[WFB_PA_TK] | b->tdm[w + 1u];
            sze = sz & ~(WFB_NX(WFB_PA_LP) & ((ty >> 2) | (tyn << 62))) & ~drg;
        }

        // Prefix, infix and postfix readings.
        const uint64_t dead = tyr | drg;
        const uint64_t live = ~dead;
        const uint64_t val = c->w[WFB_PA_VAL];
        const uint64_t oe1 = ((id | val | rp) & ~(dead | ctc | label)) | szc;
        const uint64_t inc = c->w[WFB_PB_INC];
        const uint64_t post = inc & ((oe1 << 1) | s.p_oe) & live;
        const uint64_t oe2 = oe1 | post;
        const uint64_t poe = (oe2 << 1) | s.p_oe;
        s.p_oe = oe2 >> 63;
        const uint64_t amb = st | c->w[WFB_PB_AM];
        const uint64_t px = (amb | c->w[WFB_PB_PO] | inc) & ~(poe | dead);
        // The comma operator needs no node: what follows it replaces the value so far. Other commas separate arguments.
        const uint64_t cop = cm & live & ~dsp & (p0 | (p1 & ctr));
        const uint64_t inf = (c->w[WFB_PB_IX] | (eq & ~ini) | (amb & poe)) & live;
        const uint64_t mem = id & wfb_prev(c->w[WFB_PB_MB], &s.p_mb) & live;
        const uint64_t castc = tyc & ~(szc | drg);
        const uint64_t str = c->w[WFB_PD_STR];
        const uint64_t str2 = str & wfb_prev(str, &s.p_str);
        const uint64_t cal = lp & poe & live;
        const uint64_t callee = id & ~(mem | label) & live & WFB_NX(WFB_PA_LP);
        const uint64_t dcal = cal & wfb_prev(callee, &s.p_cal);
        const uint64_t scs = c->w[WFB_PC_SC] & live;
        bad |= scs & ~poe; // &&label

        // Contexts: 1 prefix, member, called paren, sizeof expression, separators; 2 cast paren, call through a value; 3 none.
        const uint64_t none = (dead & ~(castc | term | dsp)) | label | str2 | callee | ini;
        const uint64_t x0 = px | mem | sze | dcal | stcol | ctc | (cm & ~cop) | none;
        const uint64_t x1 = castc | (cal & ~dcal) | none;
        const uint64_t opens = (lp & ~cto) | lk | quest;
        const uint64_t closes = (rp & ~ctc) | rk | tern;
        b->badw[w] = bad;
        b->gp[w] = lp & ~(cal | cto | tyr);
        b->start[w] = wfb_prev(term | ctc | stcol | cto | (cm & ~(cop | dsp) & live) | ini | cal | (lk & live) | c->w[WFB_PC_RET], &s.p_xs);

        // Event lists: reducers, own nodes, calls, ends of expressions.
        const uint64_t rdm = px | inf | castc | tern | sze;
        const uint64_t ownm = ((id & ~callee) | (val & ~str2) | (sz & ~drg) | cal | lk | quest | tern | scs | post) & ~(dead | label);
        nrd = wfb_emit_pos(b->rd, nrd, rdm, p);
        now = wfb_emit_pos(b->ow, now, ownm, p);
        ntm = wfb_emit_pos(b->tm, ntm, sm | ctc | (cm & ~cop & (live | dsp)) | (rk & live), p);
        ncal = wfb_emit_few(b->cal, ncal, cal, p);
        nsc = wfb_emit_few(b->sc, nsc, scs, p);

        // Planes back to bytes, classes and keys from tables, depth by prefix sum.
        const __m512i planes = _mm512_set_epi64(0, (long long)x1, (long long)x0, 0, 0, 0, (long long)closes, (long long)opens);
        const __m512i ctx = _mm512_gf2p8affine_epi64_epi8(_mm512_set1_epi64((long long)0x8040201008040201ull), _mm512_permutexvar_epi8(wfb_ld(wfb_t8x8r), planes), 0);
        const __m512i g = _mm512_permutex2var_epi8(wfb_ld(wfb_tg), _mm512_load_si512((const void*)(kind + p)), wfb_ld(wfb_tg + 64));
        const __m512i ix = _mm512_ternarylogic_epi32(g, ctx, _mm512_set1_epi8(0x60), 0xf8);
        const __m512i delta = _mm512_shuffle_epi8(_mm512_set4_epi32(0, 0, 0, 0x00ff0100), _mm512_and_si512(ctx, _mm512_set1_epi8(3)));
        const __m512i inc_d = _mm512_add_epi8(wfb_scan8(delta), depth0);
        const __m512i dep = _mm512_sub_epi8(inc_d, delta);
        depth0 = _mm512_permutexvar_epi8(_mm512_set1_epi8(63), inc_d);
        const __m512i dhi = _mm512_gf2p8affine_epi64_epi8(dep, _mm512_set1_epi64(0x0000000001020408ll), 0); // x << 4 in bytes
        _mm512_store_si512((void*)(b->ocls + p), _mm512_maskz_permutex2var_epi8((__mmask64)ownm, wfb_ld(wfb_oc), ix, wfb_ld(wfb_oc + 64)));
        _mm512_store_si512((void*)(b->rcls + p), _mm512_permutex2var_epi8(wfb_ld(wfb_rc), ix, wfb_ld(wfb_rc + 64)));
        _mm512_store_si512((void*)(b->lbp + p), _mm512_or_si512(dhi, _mm512_permutex2var_epi8(wfb_ld(wfb_lb), ix, wfb_ld(wfb_lb + 64))));
        _mm512_store_si512((void*)(b->rbp + p), _mm512_add_epi8(dhi, _mm512_permutex2var_epi8(wfb_ld(wfb_rb), ix, wfb_ld(wfb_rb + 64))));
        _mm512_store_si512((void*)(b->depth + p), dep);
    }
    b->nrd = nrd;
    b->now = now;
    b->ncal = ncal;
    b->ntm = ntm;
    b->nsc = nsc;
    b->nquo = nquo;
    memset(b->lbp + b->n, 0, WFX_PAD);
    memset(b->depth + b->n, 0, WFX_PAD);
}

// off[i] = distance to the nearest j > i with lbp[j] <= rbp[i], within 64 tokens; 0 when farther or nested deeper than
// the keys hold.
WFX_NOINLINE void wfb_extents(WfxCtx* restrict b)
{
    const uint32_t n = b->n;
    b->mins[0] = b->lbp;
    for (uint32_t l = 1u; l < 6u; l += 1u)
    {
        b->mins[l] = b->minb[l - 1u];
        const uint8_t* const src = b->mins[l - 1u];
        uint8_t* const dst = b->mins[l];
        const uint32_t step = 1u << (l - 1u);
        for (uint32_t p = 0u; p < n + 64u; p += 64u)
        {
            _mm512_store_si512((void*)(dst + p), _mm512_min_epu8(_mm512_load_si512((const void*)(src + p)), _mm512_loadu_si512((const void*)(src + p + step))));
        }
    }
    const __m512i iota1 = _mm512_add_epi8(wfb_ld(wfb_iota), _mm512_set1_epi8(1));
    const uint8_t* const m0 = b->mins[0];
    const uint8_t* const m1 = b->mins[1];
    const uint8_t* const m2 = b->mins[2];
    const uint8_t* const m3 = b->mins[3];
    const uint8_t* const m4 = b->mins[4];
    const uint8_t* const m5 = b->mins[5];
    for (uint32_t p = 0u; p < n; p += 64u)
    {
        const __m512i rb = _mm512_load_si512((const void*)(b->rbp + p));
        __m512i ix = iota1;
#define WFB_STEP(mm, len)                                                                                                                                         \
    ix = _mm512_mask_add_epi8(ix, _mm512_cmpgt_epu8_mask(_mm512_permutex2var_epi8(_mm512_load_si512((const void*)((mm) + p)), ix, _mm512_load_si512((const void*)((mm) + p + 64u))), rb), ix, _mm512_set1_epi8(len));
        WFB_STEP(m5, 32)
        WFB_STEP(m4, 16)
        WFB_STEP(m3, 8)
        WFB_STEP(m2, 4)
        WFB_STEP(m1, 2)
        WFB_STEP(m0, 1)
#undef WFB_STEP
        const __m512i v = _mm512_permutex2var_epi8(_mm512_load_si512((const void*)(m0 + p)), ix, _mm512_load_si512((const void*)(m0 + p + 64u)));
        const __mmask64 ok = _mm512_cmple_epu8_mask(v, rb);
        const __m512i top = _mm512_max_epu8(_mm512_load_si512((const void*)(b->depth + p)), _mm512_load_si512((const void*)(b->depth + p + 64u)));
        const uint64_t deep = (uint64_t)_mm512_cmpgt_epu8_mask(top, _mm512_set1_epi8(14));
        const __m512i o = _mm512_sub_epi8(ix, wfb_ld(wfb_iota));
        _mm512_store_si512((void*)(b->off + p), _mm512_maskz_mov_epi8(ok & (0u - (uint64_t)(deep == 0u)), o));
    }
}

BUSTER_WF_COLD static uint32_t wfb_long_extent(const WfxCtx* b, uint32_t p)
{
    // Full depths: the key's low nibble is the binding power, 255 marks a token that never stops an operator.
    const uint32_t c = b->rcls[p];
    const bool on_closer = c == WFX_CAST || c == WFX_TRED;
    const uint32_t k = b->kind[p];
    const bool opener = k == WF_TOK_LPAREN || k == WF_TOK_LBRACKET || k == WF_TOK_QUESTION;
    const __m512i di = _mm512_set1_epi8((char)((uint32_t)b->depth[p] + (opener ? 1u : 0u) - (on_closer ? 1u : 0u)));
    const __m512i pi = _mm512_set1_epi8((char)(b->rbp[p] & 15u));
    uint32_t found = b->n;
    for (uint32_t e = p + 1u; e < b->n; e += 64u)
    {
        const __m512i l = _mm512_loadu_si512((const void*)(b->lbp + e));
        const __m512i dd = _mm512_loadu_si512((const void*)(b->depth + e));
        const uint64_t live = (uint64_t)_mm512_cmpneq_epi8_mask(l, _mm512_set1_epi8((char)0xff));
        const uint64_t lt = (uint64_t)_mm512_cmplt_epu8_mask(dd, di);
        const uint64_t le = (uint64_t)_mm512_mask_cmple_epu8_mask(_mm512_cmpeq_epi8_mask(dd, di), _mm512_and_si512(l, _mm512_set1_epi8(15)), pi);
        const uint64_t m = live & (lt | le);
        if (m != 0u)
        {
            found = e + (uint32_t)_tzcnt_u64(m);
            break;
        }
    }
    return found < b->n ? found : b->n;
}

WFX_INLINE uint32_t wfb_end_of(WfxCtx* b, uint32_t p)
{
    const uint32_t o = b->off[p];
    uint32_t e = p + o;
    if (BUSTER_UNLIKELY(o == 0u))
    {
        e = wfb_long_extent(b, p);
        b->longs += 1u;
    }
    return e;
}


// Commas directly inside a grouping paren or between `?` and `:` are comma operators after all, not separators.
BUSTER_WF_COLD static void wfx_commas(WfxCtx* b, uint32_t open)
{
    const uint32_t d = (uint32_t)b->depth[open] + 1u;
    const uint8_t closer = b->kind[open] == WF_TOK_LPAREN ? WF_TOK_RPAREN : WF_TOK_COLON;
    if (b->ncw == 0u)
    {
        memset(b->cw, 0, ((size_t)(b->n >> 6) + 2u) * sizeof(uint64_t));
    }
    b->ncw += 1u;
    for (uint32_t t = open + 1u; t < b->n && !(b->kind[t] == closer && b->depth[t] == d); t += 1u)
    {
        b->cw[t >> 6] |= (uint64_t)(b->kind[t] == WF_TOK_COMMA && b->depth[t] == d) << (t & 63u);
    }
}

// Postfix ranks: a histogram of nodes per token, its prefix sum, and the reducers placed last first.
WFX_NOINLINE void wfx_ranks(WfxCtx* restrict b)
{
    const uint32_t n = b->n;
    uint16_t* const base = b->base;
    b->longs = 0u;
    b->ncw = 0u;
    for (uint32_t p = 0u; p < n; p += 64u)
    {
        const __m512i oc = _mm512_load_si512((const void*)(b->ocls + p));
        const uint64_t own = (uint64_t)_mm512_test_epi8_mask(oc, oc);
        _mm512_store_si512((void*)(base + p), _mm512_maskz_set1_epi16((__mmask32)own, 1));
        _mm512_store_si512((void*)(base + p + 32u), _mm512_maskz_set1_epi16((__mmask32)(own >> 32), 1));
        // A grouping paren's extent stops at a comma directly inside it.
        const uint64_t gp = b->gp[p >> 6];
        const __m512i of = _mm512_load_si512((const void*)(b->off + p));
        const __m512i at = _mm512_permutex2var_epi8(_mm512_load_si512((const void*)(b->kind + p)), _mm512_add_epi8(of, wfb_ld(wfb_iota)),
                                                    _mm512_load_si512((const void*)(b->kind + p + 64u)));
        const uint64_t near = (uint64_t)_mm512_mask_cmpeq_epi8_mask((__mmask64)gp, at, _mm512_set1_epi8(WF_TOK_COMMA));
        for (uint64_t m = near | (gp & (uint64_t)_mm512_testn_epi8_mask(of, of)); m != 0u; m &= m - 1u)
        {
            const uint32_t q = p + (uint32_t)_tzcnt_u64(m);
            if (((near >> (q & 63u)) & 1u) != 0u || b->kind[wfb_long_extent(b, q)] == WF_TOK_COMMA)
            {
                wfx_commas(b, q);
            }
        }
    }
    for (uint32_t i = 0u; i < b->nquo; i += 1u)
    {
        wfx_commas(b, b->quo[i]);
    }
    memset(base + n, 0, 64u * sizeof(uint16_t));
    const uint32_t ncal = b->ncal;
    for (uint32_t i = 0u; i < ncal; i += 1u)
    {
        const uint32_t e = wfb_end_of(b, b->cal[i]);
        b->re[WFX_MAX_TOK - 1u - i] = (uint16_t)e; // calls' closers, from the far end of the reducers' array
        b->ocls[e] = WFX_CLOSE;
        base[e] = 1u;
    }
    const uint32_t nrd = b->nrd;
    for (uint32_t i = 0u; i < nrd; i += 1u)
    {
        const uint32_t e = wfb_end_of(b, b->rd[i]);
        b->re[i] = (uint16_t)e;
        base[e] = (uint16_t)(base[e] + 1u);
    }
    __m512i carry = _mm512_setzero_si512();
    const __m512i z = _mm512_setzero_si512();
    for (uint32_t p = 0u; p < n; p += 32u)
    {
        const __m512i v0 = _mm512_load_si512((const void*)(base + p));
        __m512i v = _mm512_add_epi16(v0, _mm512_bslli_epi128(v0, 2));
        v = _mm512_add_epi16(v, _mm512_bslli_epi128(v, 4));
        v = _mm512_add_epi16(v, _mm512_bslli_epi128(v, 8));
        __m512i t = _mm512_shuffle_epi8(v, _mm512_set1_epi16(0x0f0e));
        t = _mm512_alignr_epi64(t, z, 6);
        t = _mm512_add_epi16(t, _mm512_alignr_epi64(t, z, 6));
        t = _mm512_add_epi16(t, _mm512_alignr_epi64(t, z, 4));
        const __m512i in = _mm512_add_epi16(_mm512_add_epi16(v, t), carry);
        _mm512_store_si512((void*)(base + p), _mm512_sub_epi16(in, v0));
        carry = _mm512_permutexvar_epi16(_mm512_set1_epi16(31), in);
    }
    const uint32_t nn = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(carry)) & 0xffffu;
    base[n] = (uint16_t)nn;
    base[n + 1u] = (uint16_t)nn;
    b->nn = nn;
    uint32_t* const rec = b->rec;
    uint8_t* const rcl = b->rcl;
    uint16_t* const push = b->push;
    memset(rcl, 0, (size_t)nn + 192u);
    memset(push, 0, ((size_t)nn + 192u) * sizeof(uint16_t));
    for (uint32_t i = nrd; i != 0u; i -= 1u)
    {
        const uint32_t p = b->rd[i - 1u];
        const uint32_t e = b->re[i - 1u];
        const uint32_t c = b->rcls[p];
        const uint32_t r = base[e];
        base[e] = (uint16_t)(r + 1u);
        rec[r] = p | (c << 16);
        rcl[r] = (uint8_t)c;
        b->rk[p] = (uint16_t)r;
        if (c >= WFX_FIRST_INFIX)
        {
            // The left operand waits on the value stack while a compound right operand is evaluated.
            const uint32_t f = base[p + 1u];
            uint32_t q = p + 1u;
            while (b->ocls[q] == 0u && q < e)
            {
                q += 1u;
            }
            const bool leaf = r == f + 1u && b->ocls[q] - 1u < 2u;
            push[f] = (uint16_t)(leaf ? push[f] : p);
        }
    }
    const uint32_t now = b->now;
    for (uint32_t i = 0u; i < now; i += 1u)
    {
        const uint32_t p = b->ow[i];
        const uint32_t r = base[p];
        const uint32_t c = b->ocls[p];
        rec[r] = p | (c << 16);
        rcl[r] = (uint8_t)c;
    }
    for (uint32_t i = 0u; i < ncal; i += 1u)
    {
        const uint32_t e = b->re[WFX_MAX_TOK - 1u - i];
        const uint32_t r = base[e];
        rec[r] = e | ((uint32_t)WFX_CLOSE << 16);
        rcl[r] = WFX_CLOSE;
    }
}

// Operation words by rank: which leaves an operation reads itself, how far the next operation is, what waits.
WFX_NOINLINE void wfx_words(WfxCtx* restrict b)
{
    const uint32_t nn = b->nn;
    const uint32_t* const rec = b->rec;
    uint64_t* const op = b->op;
    uint64_t p_leaf = 0u;
    uint64_t p_push = 0u;
    __m512i cls = _mm512_load_si512((const void*)b->rcl);
    uint64_t leaf = (uint64_t)_mm512_cmplt_epu8_mask(_mm512_sub_epi8(cls, _mm512_set1_epi8(1)), _mm512_set1_epi8(2));
    uint64_t opr = (uint64_t)_mm512_cmpge_epu8_mask(cls, _mm512_set1_epi8(WFX_FIRST_OPERAND));
    uint64_t inf = (uint64_t)_mm512_cmpge_epu8_mask(cls, _mm512_set1_epi8(WFX_FIRST_INFIX));
    uint64_t p_taken_hi = 0u;
    BUSTER_UNUSED(p_taken_hi);
    for (uint32_t r = 0u; r < nn; r += 64u)
    {
        cls = _mm512_load_si512((const void*)(b->rcl + r + 64u));
        const uint64_t leaf2 = (uint64_t)_mm512_cmplt_epu8_mask(_mm512_sub_epi8(cls, _mm512_set1_epi8(1)), _mm512_set1_epi8(2));
        const uint64_t opr2 = (uint64_t)_mm512_cmpge_epu8_mask(cls, _mm512_set1_epi8(WFX_FIRST_OPERAND));
        const uint64_t inf2 = (uint64_t)_mm512_cmpge_epu8_mask(cls, _mm512_set1_epi8(WFX_FIRST_INFIX));
        const uint64_t l1 = opr & ((leaf << 1) | (p_leaf >> 63));
        const uint64_t l2 = l1 & inf & ((leaf << 2) | (p_leaf >> 62));
        const uint64_t taken = leaf & (((opr >> 1) | (opr2 << 63)) | (((leaf >> 1) | (leaf2 << 63)) & ((inf >> 2) | (inf2 << 62))));
        const uint64_t taken2 = leaf2 & ((opr2 >> 1) | ((leaf2 >> 1) & (inf2 >> 2)));
        const uint64_t t1 = (taken >> 1) | (taken2 << 63);
        const uint64_t t2 = t1 & ((taken >> 2) | (taken2 << 62));
        const __m512i pl = _mm512_load_si512((const void*)(b->push + r));
        const __m512i ph = _mm512_load_si512((const void*)(b->push + r + 32u));
        const uint64_t pu = (uint64_t)_mm512_test_epi16_mask(pl, pl) | ((uint64_t)_mm512_test_epi16_mask(ph, ph) << 32);
        const uint64_t pf = (pu & ~l1) | (l1 & ~l2 & ((pu << 1) | (p_push >> 63))) | (l2 & ((pu << 2) | (p_push >> 62)));
        for (uint32_t k = 0u; k < 64u; k += 8u)
        {
            const uint32_t a = r + k;
            const __m512i w0 = _mm512_cvtepu32_epi64(_mm256_load_si256((const __m256i*)(const void*)(rec + a)));
            const __m512i w1 = _mm512_cvtepu32_epi64(_mm256_loadu_si256((const __m256i*)(const void*)(rec + (ptrdiff_t)a - 1)));
            const __m512i w2 = _mm512_cvtepu32_epi64(_mm256_loadu_si256((const __m256i*)(const void*)(rec + (ptrdiff_t)a - 2)));
            __m512i v = _mm512_or_si512(w0, _mm512_or_si512(_mm512_slli_epi64(w1, 48), _mm512_slli_epi64(_mm512_and_si512(w2, _mm512_set1_epi64(0xffff)), 32)));
            v = _mm512_mask_add_epi64(v, (__mmask8)(l1 >> k), v, _mm512_set1_epi64(1 << 21));
            v = _mm512_mask_add_epi64(v, (__mmask8)(l2 >> k), v, _mm512_set1_epi64(1 << 21));
            v = _mm512_mask_add_epi64(v, (__mmask8)(t1 >> k), v, _mm512_set1_epi64(1 << 24));
            v = _mm512_mask_add_epi64(v, (__mmask8)(t2 >> k), v, _mm512_set1_epi64(1 << 24));
            v = _mm512_mask_or_epi64(v, (__mmask8)(pf >> k), v, _mm512_set1_epi64(WFX_F_PUSH));
            v = _mm512_mask_or_epi64(v, (__mmask8)(taken >> k), v, _mm512_set1_epi64(WFX_F_TAKEN));
            _mm512_store_si512((void*)(op + a), v);
        }
        p_leaf = leaf;
        p_push = pu;
        leaf = leaf2;
        opr = opr2;
        inf = inf2;
    }
    // The last operation of every expression, and the token after it. Backwards: an empty expression's end does not hide
    // the end before it.
    for (uint32_t i = b->ntm; i != 0u; i -= 1u)
    {
        const uint32_t e = b->tm[i - 1u];
        if (BUSTER_UNLIKELY(b->ncw != 0u && ((b->cw[e >> 6] >> (e & 63u)) & 1u) != 0u))
        {
            continue;
        }
        const uint32_t r = (uint32_t)b->base[e] - 1u;
        op[(int32_t)r] |= WFX_F_ROOT;
        b->end[(int32_t)r] = (uint16_t)e;
    }
    for (uint32_t i = 0u; i < b->ncal; i += 1u)
    {
        const uint32_t e = b->re[WFX_MAX_TOK - 1u - i];
        const uint32_t r = (uint32_t)b->base[e] - 1u;
        op[r] |= WFX_F_ROOT;
        b->end[r] = (uint16_t)e;
    }
    for (uint32_t i = 0u; i < b->nsc; i += 1u)
    {
        const uint32_t p = b->sc[i];
        const uint32_t rr = b->rk[p];
        const uint32_t up = rec[rr + 1u];
        const uint32_t q = up & 0xffffu;
        const bool root = (op[rr] & WFX_F_ROOT) != 0u;
        const bool chain = !root && (up >> 16) == WFX_SCRED && b->kind[q] == b->kind[p] && b->depth[q] == b->depth[p];
        const uint64_t f = (chain ? WFX_F_CHAIN : 0u) | (root ? WFX_F_DST : 0u);
        op[rr] |= f;
        op[b->base[p]] |= f;
    }
    for (uint32_t i = 0u; i < b->nquo; i += 1u)
    {
        const uint32_t colon = wfb_end_of(b, b->quo[i]);
        const uint32_t rr = b->rk[colon];
        if (b->ocls[colon] == WFX_CPUSH && (op[rr] & WFX_F_ROOT) != 0u && b->end[rr] == wfb_end_of(b, colon))
        {
            op[b->base[colon]] |= WFX_F_DST;
        }
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// The evaluator.

// A leaf's value; slot is the value-stack slot whose register a name that is not a local loads into.
WFX_INLINE WfVal wfx_leaf(WfEngine* eng, const WfxCtx* b, uint32_t t, uint32_t slot, uint32_t* mc)
{
    const uint32_t d = b->data[t];
    const bool is_id = b->kind[t] == WF_TOK_IDENT;
    const WfVal bv = eng->binds[is_id ? d : 0u];
    WfVal v = is_id ? bv : wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)d);
    if (BUSTER_UNLIKELY(is_id && !wf_bind_is_fast(bv)))
    {
        eng->mop_count = *mc;
        v = wf_leaf_warm(eng, b->t0 + t, wf_sreg[slot]);
        *mc = eng->mop_count;
    }
    return v;
}

// A value that waits as a left operand must not stay in rax, rcx or rdx, which calls, shifts and divisions use.
WFX_INLINE WfVal wfx_settle(WfEngine* eng, WfVal v, uint32_t slot, uint32_t push_op_tok, uint32_t* mc)
{
    if (BUSTER_UNLIKELY(((uint32_t)v & 0x6fu) <= WF_REG_RDX && slot < 5u))
    {
        const uint8_t nr = wf_sreg[slot];
        eng->mops[*mc] = wf_mop_pack(WF_MOP_MOV_RR, 3u, nr, wf_val_reg(v), 0u, 0u, 0);
        *mc += 1u;
        v = (v & ~UINT64_C(15)) | (uint64_t)nr;
    }
    if (BUSTER_UNLIKELY(slot >= 5u))
    {
        eng->expr_io[0] = v;
        eng->expr_io[1] = (uint64_t)wf_op_lut32[push_op_tok];
        eng->mop_count = *mc;
        v = wf_expr_spill_vtop_io_cold(eng);
        *mc = eng->mop_count;
    }
    return v;
}

WFX_INLINE WfVal wfx_assign(WfEngine* eng, WfVal lv, WfVal rv, uint32_t target_reg, bool root, uint32_t slot, uint32_t* mcp, uint32_t* cc)
{
    WfVal v;
    const uint32_t lv_lo = (uint32_t)lv;
    const uint32_t rv_lo = (uint32_t)rv;
    const uint32_t lv_ty = lv_lo >> 8;
    const uint32_t rv_ty = rv_lo >> 8;
    const uint32_t lm = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
    const uint32_t rm = (rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
    const uint32_t lsz = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (lv_ty & 3u);
    const uint32_t rsz = (rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (rv_ty & 3u);
    const uint32_t r_imm_i32 = (uint32_t)(rv_ty == 2u) & (uint32_t)((rv_lo & BUSTER_WF_VAL_IMM) != 0u);
    const bool l_is_reg = (lv_lo & BUSTER_WF_VAL_LVAL) == 0u;
    const uint32_t w_bad = (uint32_t)(lsz == 3u) & (uint32_t)(rsz != 3u) & (1u - r_imm_i32);
    const uint32_t n_bad = (uint32_t)(lsz < 2u) & ((uint32_t)l_is_reg | (uint32_t)(!root));
    if (BUSTER_LIKELY(((lv_ty & lm) | (rv_ty & rm) | w_bad | n_bad) == 0u))
    {
        uint32_t mc = *mcp;
        uint32_t sr;
        if (l_is_reg)
        {
            sr = lv_lo & 15u;
        }
        else if (BUSTER_LIKELY(slot < 8u) || (rv_lo & (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) != 0u)
        {
            sr = ((lv_lo & BUSTER_WF_VAL_STACK) != 0u || (lv_lo & 15u) != target_reg) ? target_reg : (target_reg == WF_REG_R11 ? (uint32_t)WF_REG_RCX : (uint32_t)WF_REG_R11);
        }
        else
        {
            sr = rv_lo & 15u;
        }
        const uint32_t tcls = (rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (rv_ty & 7u);
        const uint32_t load_lo = (r_imm_i32 != 0u && lsz == 3u) ? (WF_MOP_MOV_RI32 | (3u << 6)) : wf_load_mop_lut[(((rv_lo >> 4) & 3u) << 3) | tcls];
        wf_store_mop32(eng, mc, load_lo | (sr << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));
        mc += (uint32_t)((rv_lo & 0x3fu) != sr);
        const uint32_t st_op_sz = (UINT32_C(0xE4A4A6A5) >> (lsz << 3)) & 0xffu;
        wf_store_mop32(eng, mc, st_op_sz | (sr << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));
        mc += (uint32_t)(!l_is_reg);
        const bool mv = !l_is_reg && slot < 8u && sr != target_reg;
        wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_MOV_RR, lsz == 3u ? 3u : 2u, target_reg, sr, 0u, 0u, 0));
        mc += (uint32_t)mv;
        *mcp = mc;
        *cc = 0u;
        v = wf_val_pack((uint8_t)(mv ? target_reg : sr), 0u, lv_ty, 0);
    }
    else
    {
        eng->expr_io[0] = lv;
        eng->expr_io[1] = (uint64_t)WF_TOK_ASSIGN | ((uint64_t)target_reg << 8);
        eng->expr_io[2] = rv;
        eng->mop_count = *mcp;
        v = wf_expr_binop_io_cold(eng);
        *mcp = eng->mop_count;
        *cc = (uint32_t)eng->expr_io[3];
    }
    return v;
}

WFX_INLINE WfVal wfx_binop(WfEngine* eng, uint32_t tok, WfVal lv, WfVal rv, uint32_t target_reg, uint32_t* mcp, uint32_t* ccp)
{
    WfVal v;
    const uint32_t lv_lo = (uint32_t)lv;
    const uint32_t rv_lo = (uint32_t)rv;
    const uint32_t lv_ty = lv_lo >> 8;
    const uint32_t rv_ty = rv_lo >> 8;
    const uint32_t op_idx = (wf_op_lut32[tok] & 15u);
    const uint32_t rv_op_sz = wf_binop_op64[op_idx | (rv_lo & 0x30u)];
    const bool is_cmp = (rv_op_sz & BUSTER_WF_BCMP) != 0u;
    const uint32_t l_eff = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 7u : ((lv_ty & 3u) < 2u ? 2u : (lv_ty & 7u));
    const uint32_t r_eff = (rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 7u : ((rv_ty & 3u) < 2u ? 2u : (rv_ty & 7u));
    const uint32_t pmask = is_cmp ? BUSTER_WF_TY_ARRAY : ~7u;
    const uint32_t bad_l = lv_ty & ((lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? pmask : ~7u);
    const uint32_t bad_r = rv_ty & ((rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? pmask : ~7u);
    const uint32_t r_imm32 = (uint32_t)(rv_ty == 2u) & (uint32_t)((rv_lo & BUSTER_WF_VAL_IMM) != 0u);
    const uint32_t sz_bad = ((l_eff ^ r_eff) & 1u) & (1u - ((l_eff & 1u) & r_imm32));
    if (BUSTER_LIKELY(((rv_op_sz & 0x100u) | bad_l | bad_r | sz_bad) == 0u && (rv_lo & 0x210u) != 0x10u && ((lv_lo & rv_lo) & BUSTER_WF_VAL_IMM) == 0u &&
                      (rv_lo & 0x6fu) != target_reg))
    {
        uint32_t mc = *mcp;
        const bool cmp_reg_lv = is_cmp && ((lv_lo & 0x30u) == 0u);
        const uint32_t op_dst = cmp_reg_lv ? lv_lo & 15u : target_reg;
        const uint32_t l_tcls = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (lv_ty & 7u);
        wf_store_mop32(eng, mc, wf_load_mop_lut[(((lv_lo >> 4) & 3u) << 3) | l_tcls] | (target_reg << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));
        mc += (uint32_t)(!cmp_reg_lv && ((lv_lo & 0x3fu) != target_reg));
        const uint32_t cc = wf_cc_lut[((l_eff | r_eff) >> 2) & 1u][(op_idx - 3u) & 7u];
        const uint32_t is_uns_shr = (op_idx == 10u && (l_eff & 4u) != 0u) ? 1u : 0u;
        wf_store_mop32(eng, mc++, ((rv_op_sz & 0xffu) - is_uns_shr) | ((l_eff & 1u) << 6) | (op_dst << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));
        wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_SETCC, 2u, target_reg, 0u, cc, 0u, 0));
        mc += (uint32_t)is_cmp;
        const uint32_t res_ty = is_cmp ? 2u : ((op_idx == 9u || op_idx == 10u) ? l_eff : (l_eff | r_eff));
        *mcp = mc;
        *ccp = is_cmp ? cc : 0u;
        v = (uint64_t)target_reg | ((uint64_t)res_ty << 8);
    }
    else
    {
        eng->expr_io[0] = lv;
        eng->expr_io[1] = (uint64_t)tok | ((uint64_t)target_reg << 8);
        eng->expr_io[2] = rv;
        eng->mop_count = *mcp;
        v = wf_expr_binop_io_cold(eng);
        *mcp = eng->mop_count;
        *ccp = (uint32_t)eng->expr_io[3];
    }
    return v;
}

// The type a cast's parenthesis names: close is the closing paren's token.
WFX_NOINLINE uint32_t wfx_cast_type(WfEngine* eng, const WfxCtx* b, uint32_t close)
{
    const uint8_t* const kind = b->kind;
    uint32_t o = close - 1u;
    while (kind[o] != WF_TOK_LPAREN)
    {
        o -= 1u;
    }
    uint32_t cty = 0u;
    bool ok = false;
    const uint64_t tr = wf_parse_fast_type_warm(eng, b->t0 + o + 1u, b->t0 + b->n);
    if (tr != UINT64_MAX)
    {
        uint32_t q = (uint32_t)(tr >> 32) - b->t0;
        cty = (uint32_t)tr & BUSTER_WF_TY_MASK;
        while (kind[q] == WF_TOK_STAR || kind[q] == WF_TOK_KW_CONST || kind[q] == WF_TOK_KW_RESTRICT || kind[q] == WF_TOK_KW_VOLATILE)
        {
            cty = kind[q] == WF_TOK_STAR ? wf_ty_ptr_warm(cty) : cty;
            q += 1u;
        }
        ok = q == close;
    }
    if (BUSTER_UNLIKELY(!ok))
    {
        (void)wf_parse_type_name_cold(eng, b->t0 + o + 1u, b->t0 + b->n, &cty);
    }
    return cty;
}

#define WFX_OPS 128u
#define WFX_NEXT                                                       \
    do                                                                 \
    {                                                                  \
        const uint32_t nx = c + 1u + (((uint32_t)w >> 24) & 3u);       \
        const uint64_t wn = b->op[nx];                                 \
        const bool rt = ((uint32_t)w & WFX_F_ROOT) != 0u;              \
        last = c;                                                      \
        c = nx;                                                        \
        w = wn;                                                        \
        goto* tab[rt ? 0u : ((uint32_t)wn >> 16) & 127u];              \
    } while (0)
// The value so far waits for an operator still to come.
#define WFX_PUSH                                                                                      \
    if (((uint32_t)w & WFX_F_PUSH) != 0u)                                                             \
    {                                                                                                 \
        vstk[vsp] = wfx_settle(eng, vtop, rb + vsp, b->kind[b->push[c - (((uint32_t)w >> 21) & 3u)]], &mc); \
        vsp += 1u;                                                                                    \
        cc = 0u;                                                                                      \
    }
#define WFX_TARGET (((uint32_t)w & WFX_F_ROOT) != 0u ? dst : (uint32_t)wf_sreg[rb + vsp])
// The operand of a one-operand operation: a leaf of its own, or the value so far.
#define WFX_OPERAND(n)                                                   \
    WFX_PUSH                                                             \
    if ((n) != 0u)                                                       \
    {                                                                    \
        vtop = wfx_leaf(eng, b, (uint32_t)(w >> 48), rb + vsp, &mc);     \
        cc = 0u;                                                         \
    }
#define WFX_OPERANDS(n)                                                                                 \
    WFX_PUSH                                                                                            \
    WfVal lv;                                                                                           \
    WfVal rv;                                                                                           \
    if ((n) == 0u)                                                                                      \
    {                                                                                                   \
        vsp -= 1u;                                                                                      \
        lv = vstk[vsp];                                                                                 \
        rv = vtop;                                                                                      \
    }                                                                                                   \
    else                                                                                                \
    {                                                                                                   \
        lv = (n) == 2u ? wfx_leaf(eng, b, (uint32_t)(w >> 32) & 0xffffu, rb + vsp, &mc) : vtop;         \
        if ((n) == 1u || BUSTER_UNLIKELY(rb + vsp >= 5u))                                               \
        {                                                                                               \
            lv = wfx_settle(eng, lv, rb + vsp, b->kind[(uint32_t)w & 0xffffu], &mc);                    \
        }                                                                                               \
        rv = wfx_leaf(eng, b, (uint32_t)(w >> 48), rb + vsp + 1u, &mc);                                 \
    }

// Evaluates the expression at token p as wf_eval_expr does; same arguments, same result.
BUSTER_WF_HOT_BE_PM
static WfExprOut wfx_expr(WfEngine* eng, uint32_t p, uint32_t d_osp)
{
    static const void* const tab[WFX_OPS] = {
        [0 ... 127] = &&x_bad,
        [0] = &&x_ret,
        [WFX_ID] = &&x_leaf,
        [WFX_INT] = &&x_leaf,
        [WFX_ATOM] = &&x_atom,
        [WFX_DCALL] = &&x_dcall,
        [WFX_ICALL] = &&x_postfix0, [WFX_ICALL + 32] = &&x_postfix1,
        [WFX_XOPEN] = &&x_postfix0, [WFX_XOPEN + 32] = &&x_postfix1,
        [WFX_MEMB] = &&x_memb0, [WFX_MEMB + 32] = &&x_memb1,
        [WFX_POST] = &&x_post0, [WFX_POST + 32] = &&x_post1,
        [WFX_SCPUSH] = &&x_scpush0, [WFX_SCPUSH + 32] = &&x_scpush1,
        [WFX_QPUSH] = &&x_qpush0, [WFX_QPUSH + 32] = &&x_qpush1,
        [WFX_CPUSH] = &&x_cpush0, [WFX_CPUSH + 32] = &&x_cpush1,
        [WFX_SCRED] = &&x_scred0, [WFX_SCRED + 32] = &&x_scred1,
        [WFX_TRED] = &&x_tred0, [WFX_TRED + 32] = &&x_tred1,
        [WFX_NEG] = &&x_unary0, [WFX_NEG + 32] = &&x_unary1,
        [WFX_LNOT] = &&x_unary0, [WFX_LNOT + 32] = &&x_unary1,
        [WFX_DEREF] = &&x_unary0, [WFX_DEREF + 32] = &&x_unary1,
        [WFX_PRE] = &&x_unary0, [WFX_PRE + 32] = &&x_unary1,
        [WFX_ADDR] = &&x_addr0, [WFX_ADDR + 32] = &&x_addr1,
        [WFX_CAST] = &&x_cast0, [WFX_CAST + 32] = &&x_cast1,
        [WFX_ASG] = &&x_asg0, [WFX_ASG + 32] = &&x_asg1, [WFX_ASG + 64] = &&x_asg2,
        [WFX_CASG] = &&x_cold0, [WFX_CASG + 32] = &&x_cold1, [WFX_CASG + 64] = &&x_cold2,
        [WFX_DIV] = &&x_cold0, [WFX_DIV + 32] = &&x_cold1, [WFX_DIV + 64] = &&x_cold2,
        [WFX_ALU] = &&x_alu0, [WFX_ALU + 32] = &&x_alu1, [WFX_ALU + 64] = &&x_alu2,
        [WFX_SHIFT] = &&x_alu0, [WFX_SHIFT + 32] = &&x_alu1, [WFX_SHIFT + 64] = &&x_alu2,
        [WFX_CMP] = &&x_cmp0, [WFX_CMP + 32] = &&x_cmp1, [WFX_CMP + 64] = &&x_cmp2,
    };
    WfxCtx* const b = wfx_g;
    WfExprOut result;
    const uint32_t q = p - b->t0;
    if (BUSTER_UNLIKELY(q >= b->n || ((b->start[q >> 6] >> (q & 63u)) & 1u) == 0u))
    {
        result = wf_eval_expr_scalar(eng, p, d_osp);
    }
    else
    {
        if (BUSTER_UNLIKELY(eng->mop_count >= (BUSTER_WF_MOP_RING_CAP - 2048u)))
        {
            wf_flush_mops_cold(eng);
        }
        uint32_t c = b->base[q];
        uint64_t w = b->op[c];
        c += ((uint32_t)w & WFX_F_TAKEN) != 0u ? 1u + (((uint32_t)w >> 24) & 3u) : 0u;
        w = b->op[c];
        const uint32_t sb = eng->expr_stk_top;
        WfVal* const vstk = eng->expr_vstk + sb;
        uint64_t* const meta = eng->expr_sc_meta + sb;
        const uint32_t rb = (d_osp >> 16) & 7u;
        const uint32_t dst = (d_osp >> 8) & 15u;
        uint32_t mc = eng->mop_count;
        uint32_t vsp = 0u;
        uint32_t cc = 0u;
        uint32_t last = c;
        WfVal vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, 0);
        d_osp &= ~UINT32_C(0x3f);
        goto* tab[((uint32_t)w >> 16) & 127u];

    x_leaf:
        WFX_PUSH
        vtop = wfx_leaf(eng, b, (uint32_t)w & 0xffffu, rb + vsp, &mc);
        cc = 0u;
        WFX_NEXT;

    x_atom:
        WFX_PUSH
        {
            const uint32_t t = (uint32_t)w & 0xffffu;
            eng->expr_io[0] = (uint64_t)(b->t0 + t);
            eng->expr_io[2] = (uint64_t)d_osp;
            eng->expr_io[3] = (uint64_t)vsp;
            eng->mop_count = mc;
            vtop = wf_expr_rare_atom_warm(eng);
            mc = eng->mop_count;
            cc = 0u;
            if (b->rcls[t] == WFX_SIZEOF)
            {
                c = b->rk[t]; // past the operand
                w = b->op[c];
            }
        }
        WFX_NEXT;

    x_dcall:
        WFX_PUSH
        {
            const uint32_t t = ((uint32_t)w & 0xffffu) - 1u;
            eng->expr_io[0] = (uint64_t)(b->t0 + t);
            eng->expr_io[2] = (uint64_t)d_osp;
            eng->expr_io[3] = (uint64_t)vsp;
            eng->mop_count = mc;
            vtop = wf_eval_direct_call_hot(eng, b->data[t]);
            mc = eng->mop_count;
            cc = 0u;
            c = b->base[(uint32_t)eng->expr_io[0] - 1u - b->t0];
            w = b->op[c];
        }
        WFX_NEXT;

#define WFX_DO_POSTFIX(n)                                                                                    \
    {                                                                                                        \
        WFX_OPERAND(n)                                                                                       \
        eng->expr_io[0] = vtop;                                                                              \
        eng->expr_io[1] = (uint64_t)(b->t0 + ((uint32_t)w & 0xffffu));                                       \
        eng->expr_io[2] = (uint64_t)d_osp;                                                                   \
        eng->expr_io[3] = (uint64_t)vsp;                                                                     \
        eng->mop_count = mc;                                                                                 \
        vtop = wf_expr_postfix_slow_io_cold(eng);                                                            \
        mc = eng->mop_count;                                                                                 \
        cc = 0u;                                                                                             \
        c = b->base[(uint32_t)eng->expr_io[1] - 1u - b->t0];                                                 \
        w = b->op[c];                                                                                        \
    }                                                                                                        \
    WFX_NEXT;
    x_postfix0:
        WFX_DO_POSTFIX(0u)
    x_postfix1:
        WFX_DO_POSTFIX(1u)

#define WFX_DO_MEMB(n)                                                                                                                      \
    {                                                                                                                                       \
        WFX_OPERAND(n)                                                                                                                      \
        const uint32_t t = (uint32_t)w & 0xffffu;                                                                                           \
        const uint32_t lo = (uint32_t)vtop;                                                                                                 \
        const uint32_t is_arr = (uint32_t)(b->kind[t - 1u] == WF_TOK_ARROW);                                                                \
        if (BUSTER_LIKELY(is_arr == 0u || (lo & (uint32_t)(BUSTER_WF_VAL_IMM | (BUSTER_WF_TY_ARRAY << 8))) == 0u))                          \
        {                                                                                                                                   \
            const WfVal mf = wf_member_lookup(eng, wf_val_struct_id(vtop), b->data[t]);                                                     \
            const uint32_t sv = wf_sreg[rb + vsp];                                                                                          \
            const uint32_t need_ld = is_arr & ((lo & (uint32_t)BUSTER_WF_VAL_LVAL) != 0u ? 1u : 0u);                                        \
            wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, sv, lo & 15u, 0u, 0u, wf_val_disp(vtop)));                                \
            mc += need_ld;                                                                                                                  \
            const uint32_t base_reg = need_ld != 0u ? sv : lo & 15u;                                                                        \
            const uint32_t add_disp = is_arr != 0u ? 0u : (uint32_t)(vtop >> 32);                                                           \
            const uint32_t add_fl = is_arr != 0u ? 0u : lo & (uint32_t)BUSTER_WF_VAL_STACK;                                                 \
            vtop = (uint64_t)((uint32_t)mf | base_reg | add_fl) | ((uint64_t)((uint32_t)wf_val_disp(mf) + add_disp) << 32);                 \
        }                                                                                                                                   \
        else                                                                                                                                \
        {                                                                                                                                   \
            eng->expr_io[0] = vtop;                                                                                                         \
            eng->expr_io[1] = (uint64_t)(b->t0 + t - 1u);                                                                                   \
            eng->expr_io[2] = (uint64_t)d_osp;                                                                                              \
            eng->expr_io[3] = (uint64_t)vsp;                                                                                                \
            eng->mop_count = mc;                                                                                                            \
            vtop = wf_expr_postfix_slow_io_cold(eng);                                                                                       \
            mc = eng->mop_count;                                                                                                            \
        }                                                                                                                                   \
        cc = 0u;                                                                                                                            \
    }                                                                                                                                       \
    WFX_NEXT;
    x_memb0:
        WFX_DO_MEMB(0u)
    x_memb1:
        WFX_DO_MEMB(1u)

#define WFX_DO_POST(n)                                                                \
    {                                                                                 \
        WFX_OPERAND(n)                                                                \
        const bool inc = b->kind[(uint32_t)w & 0xffffu] == WF_TOK_INC;                \
        const uint8_t sv = wf_sreg[rb + vsp];                                         \
        eng->mop_count = mc;                                                          \
        const WfVal x = wf_emit_incdec_warm(eng, vtop, 2u | (uint32_t)inc, sv);       \
        vtop = BUSTER_LIKELY(x != UINT64_MAX) ? x : wf_emit_post_incdec_cold(eng, vtop, inc, sv); \
        mc = eng->mop_count;                                                          \
        cc = 0u;                                                                      \
    }                                                                                 \
    WFX_NEXT;
    x_post0:
        WFX_DO_POST(0u)
    x_post1:
        WFX_DO_POST(1u)

#define WFX_DO_SCPUSH(n)                                                                                                  \
    {                                                                                                                     \
        WFX_OPERAND(n)                                                                                                    \
        const bool is_or = b->kind[(uint32_t)w & 0xffffu] == WF_TOK_LOR;                                                  \
        const bool chain = ((uint32_t)w & WFX_F_CHAIN) != 0u;                                                             \
        uint32_t lbl;                                                                                                     \
        if (chain)                                                                                                        \
        {                                                                                                                 \
            lbl = (uint32_t)meta[vsp - 1u];                                                                               \
        }                                                                                                                 \
        else if (((uint32_t)w & WFX_F_DST) != 0u && (d_osp & 0x80000u) != 0u && !is_or)                                   \
        {                                                                                                                 \
            lbl = eng->expr_cond_false_lbl;                                                                               \
        }                                                                                                                 \
        else                                                                                                              \
        {                                                                                                                 \
            lbl = eng->label_count++;                                                                                     \
        }                                                                                                                 \
        eng->mop_count = mc;                                                                                              \
        wf_emit_sc_branch_warm(eng, vtop, cc, wf_sreg[rb + vsp], is_or, lbl);                                             \
        mc = eng->mop_count;                                                                                              \
        if (!chain)                                                                                                       \
        {                                                                                                                 \
            meta[vsp] = lbl;                                                                                              \
            vstk[vsp] = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, 0);                                                        \
            vsp += 1u;                                                                                                    \
        }                                                                                                                 \
        cc = 0u;                                                                                                          \
    }                                                                                                                     \
    WFX_NEXT;
    x_scpush0:
        WFX_DO_SCPUSH(0u)
    x_scpush1:
        WFX_DO_SCPUSH(1u)

#define WFX_DO_QPUSH(n)                                                                    \
    {                                                                                      \
        WFX_OPERAND(n)                                                                     \
        const uint32_t lbl_sc = eng->label_count++;                                        \
        const uint32_t lbl_end = eng->label_count++;                                       \
        eng->mop_count = mc;                                                               \
        wf_emit_sc_branch_warm(eng, vtop, cc, wf_sreg[rb + vsp], false, lbl_sc);           \
        mc = eng->mop_count;                                                               \
        meta[vsp] = ((uint64_t)lbl_end << 32) | (uint64_t)lbl_sc;                          \
        vstk[vsp] = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, 0);                             \
        vsp += 1u;                                                                         \
        cc = 0u;                                                                           \
    }                                                                                      \
    WFX_NEXT;
    x_qpush0:
        WFX_DO_QPUSH(0u)
    x_qpush1:
        WFX_DO_QPUSH(1u)

#define WFX_DO_CPUSH(n)                                                                                                       \
    {                                                                                                                         \
        WFX_OPERAND(n)                                                                                                        \
        const uint64_t qv = meta[vsp - 1u];                                                                                   \
        const uint32_t treg = ((uint32_t)w & WFX_F_DST) != 0u ? dst : (uint32_t)wf_sreg[rb + vsp - 1u];                       \
        const uint32_t tty = wf_val_type(vtop);                                                                               \
        eng->mop_count = mc;                                                                                                  \
        if (BUSTER_UNLIKELY(wf_ty_tern_in_memory(tty)))                                                                       \
        {                                                                                                                     \
            wf_emit_tern_addr(eng, vtop, (uint8_t)treg);                                                                      \
        }                                                                                                                     \
        else                                                                                                                  \
        {                                                                                                                     \
            wf_emit_load_warm(eng, vtop, (uint8_t)treg);                                                                      \
        }                                                                                                                     \
        wf_em_raw(eng, WF_MOP_JMP_REL32 | (2u << 6) | (BUSTER_WF_MOP_FLAG_BRANCH << 20), (uint32_t)(qv >> 32));               \
        wf_em_raw(eng, WF_MOP_LABEL | (BUSTER_WF_MOP_FLAG_LABEL << 20), (uint32_t)qv);                                        \
        mc = eng->mop_count;                                                                                                  \
        const uint64_t nonneg = (wf_val_is_imm(vtop) && wf_val_disp(vtop) >= 0) ? 0x10u : 0u;                                 \
        meta[vsp - 1u] = (qv & UINT64_C(0xffffffff00000000)) | ((uint64_t)(tty & BUSTER_WF_TY_MASK) << 8) | nonneg | (uint64_t)treg; \
        cc = 0u;                                                                                                              \
    }                                                                                                                         \
    WFX_NEXT;
    x_cpush0:
        WFX_DO_CPUSH(0u)
    x_cpush1:
        WFX_DO_CPUSH(1u)

#define WFX_DO_TRED(n)                                              \
    {                                                               \
        WFX_OPERAND(n)                                              \
        vsp -= 1u;                                                  \
        eng->mop_count = mc;                                        \
        vtop = wf_expr_tern_reduce_cold(eng, meta[vsp], vtop);      \
        mc = eng->mop_count;                                        \
        cc = 0u;                                                    \
    }                                                               \
    WFX_NEXT;
    x_tred0:
        WFX_DO_TRED(0u)
    x_tred1:
        WFX_DO_TRED(1u)

#define WFX_DO_SCRED(n)                                                                                                          \
    {                                                                                                                            \
        WFX_OPERAND(n)                                                                                                           \
        if (((uint32_t)w & WFX_F_CHAIN) == 0u)                                                                                   \
        {                                                                                                                        \
            const bool is_or = b->kind[(uint32_t)w & 0xffffu] == WF_TOK_LOR;                                                     \
            vsp -= 1u;                                                                                                           \
            const uint32_t lbl = (uint32_t)meta[vsp];                                                                            \
            const uint32_t tgt = WFX_TARGET;                                                                                     \
            eng->mop_count = mc;                                                                                                 \
            if (((uint32_t)w & WFX_F_ROOT) != 0u && (d_osp & 0x80000u) != 0u)                                                    \
            {                                                                                                                    \
                const uint32_t flbl = eng->expr_cond_false_lbl;                                                                  \
                if (cc == 0u && wf_val_is_imm(vtop))                                                                             \
                {                                                                                                                \
                    if (wf_val_disp(vtop) == 0)                                                                                  \
                    {                                                                                                            \
                        wf_em_raw(eng, WF_MOP_JMP_REL32 | (2u << 6) | (BUSTER_WF_MOP_FLAG_BRANCH << 20), flbl);                  \
                    }                                                                                                            \
                }                                                                                                                \
                else                                                                                                             \
                {                                                                                                                \
                    wf_emit_sc_branch_warm(eng, vtop, cc, (uint8_t)tgt, false, flbl);                                            \
                }                                                                                                                \
                if (is_or)                                                                                                       \
                {                                                                                                                \
                    wf_em_raw(eng, WF_MOP_LABEL | (BUSTER_WF_MOP_FLAG_LABEL << 20), lbl);                                        \
                }                                                                                                                \
                vtop = wf_val_pack((uint8_t)tgt, 0u, 2u, 0);                                                                     \
                cc = 1u;                                                                                                         \
            }                                                                                                                    \
            else                                                                                                                 \
            {                                                                                                                    \
                vtop = wf_expr_sc_val_reduce_cold(eng, vtop, (uint8_t)tgt, lbl, is_or ? 2u : 1u);                                \
                cc = 0u;                                                                                                         \
            }                                                                                                                    \
            mc = eng->mop_count;                                                                                                 \
        }                                                                                                                        \
    }                                                                                                                            \
    WFX_NEXT;
    x_scred0:
        WFX_DO_SCRED(0u)
    x_scred1:
        WFX_DO_SCRED(1u)

#define WFX_DO_UNARY(n, uop, cty)                                                                         \
    {                                                                                                     \
        WFX_OPERAND(n)                                                                                    \
        const uint32_t tgt = WFX_TARGET;                                                                  \
        eng->mop_count = mc;                                                                              \
        const uint32_t ty = (cty);                                                                        \
        eng->expr_io[0] = vtop;                                                                           \
        eng->expr_io[1] = (uint64_t)(uop) | ((uint64_t)tgt << 8) | ((uint64_t)ty << 16);                  \
        vtop = wf_expr_unary_io_cold(eng);                                                                \
        mc = eng->mop_count;                                                                              \
        cc = (uint32_t)eng->expr_io[3];                                                                   \
    }                                                                                                     \
    WFX_NEXT;
    x_unary0:
        WFX_DO_UNARY(0u, b->kind[(uint32_t)w & 0xffffu], 0u)
    x_unary1:
        WFX_DO_UNARY(1u, b->kind[(uint32_t)w & 0xffffu], 0u)
    x_cast0:
        WFX_DO_UNARY(0u, 0xfeu, wfx_cast_type(eng, b, (uint32_t)w & 0xffffu))
    x_cast1:
        WFX_DO_UNARY(1u, 0xfeu, wfx_cast_type(eng, b, (uint32_t)w & 0xffffu))

#define WFX_DO_ADDR(n)                                                                                                                            \
    {                                                                                                                                             \
        WFX_OPERAND(n)                                                                                                                            \
        const uint32_t tgt = WFX_TARGET;                                                                                                          \
        const uint32_t ty = wf_val_type(vtop);                                                                                                    \
        if (BUSTER_LIKELY((vtop & BUSTER_WF_VAL_LVAL) != 0u &&                                                                                    \
                          ((ty & ~7u) == 0u || ((ty & BUSTER_WF_TY_STRUCT) != 0u && (ty & BUSTER_WF_TY_PTR_MASK) == 0u))))                        \
        {                                                                                                                                         \
            const int32_t d = wf_val_disp(vtop);                                                                                                  \
            const uint32_t reg = (uint32_t)vtop & 15u;                                                                                            \
            wf_mop_put(eng, mc, d != 0 ? wf_mop_pack(WF_MOP_LEA_DISP, 3u, tgt, reg, 0u, 0u, d) : wf_mop_pack(WF_MOP_MOV_RR, 3u, tgt, reg, 0u, 0u, 0)); \
            mc += (uint32_t)(d != 0 || reg != tgt);                                                                                               \
            const uint32_t pty = 3u | (wf_ty_is_bool(ty) ? 0u : BUSTER_WF_TY_UNSIGNED) | (1u << BUSTER_WF_TY_PTR_SHIFT) |                         \
                                 ((ty & BUSTER_WF_TY_STRUCT) != 0u ? (ty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_SID_MASK))                         \
                                                                   : (((ty & 3u) << BUSTER_WF_TY_PELEM_SHIFT) | ((ty & 4u) << 21)));              \
            vtop = wf_val_pack((uint8_t)tgt, 0u, pty, 0);                                                                                         \
            cc = 0u;                                                                                                                              \
        }                                                                                                                                         \
        else                                                                                                                                      \
        {                                                                                                                                         \
            eng->mop_count = mc;                                                                                                                  \
            eng->expr_io[0] = vtop;                                                                                                               \
            eng->expr_io[1] = (uint64_t)WF_TOK_AMP | ((uint64_t)tgt << 8);                                                                        \
            vtop = wf_expr_unary_io_cold(eng);                                                                                                    \
            mc = eng->mop_count;                                                                                                                  \
            cc = (uint32_t)eng->expr_io[3];                                                                                                       \
        }                                                                                                                                         \
    }                                                                                                                                             \
    WFX_NEXT;
    x_addr0:
        WFX_DO_ADDR(0u)
    x_addr1:
        WFX_DO_ADDR(1u)

#define WFX_DO_ASG(n)                                                                                                      \
    {                                                                                                                      \
        WFX_OPERANDS(n)                                                                                                    \
        vtop = wfx_assign(eng, lv, rv, WFX_TARGET, ((uint32_t)w & WFX_F_ROOT) != 0u, rb + vsp, &mc, &cc);                  \
    }                                                                                                                      \
    WFX_NEXT;
    x_asg0:
        WFX_DO_ASG(0u)
    x_asg1:
        WFX_DO_ASG(1u)
    x_asg2:
        WFX_DO_ASG(2u)

#define WFX_DO_BIN(n)                                                                             \
    {                                                                                             \
        WFX_OPERANDS(n)                                                                           \
        vtop = wfx_binop(eng, b->kind[(uint32_t)w & 0xffffu], lv, rv, WFX_TARGET, &mc, &cc);      \
    }                                                                                             \
    WFX_NEXT;
    x_alu0:
        WFX_DO_BIN(0u)
    x_alu1:
        WFX_DO_BIN(1u)
    x_alu2:
        WFX_DO_BIN(2u)
    x_cmp0:
        WFX_DO_BIN(0u)
    x_cmp1:
        WFX_DO_BIN(1u)
    x_cmp2:
        WFX_DO_BIN(2u)

#define WFX_DO_COLD(n)                                                                                        \
    {                                                                                                         \
        WFX_OPERANDS(n)                                                                                       \
        eng->expr_io[0] = lv;                                                                                 \
        eng->expr_io[1] = (uint64_t)b->kind[(uint32_t)w & 0xffffu] | ((uint64_t)WFX_TARGET << 8);             \
        eng->expr_io[2] = rv;                                                                                 \
        eng->mop_count = mc;                                                                                  \
        vtop = wf_expr_binop_io_cold(eng);                                                                    \
        mc = eng->mop_count;                                                                                  \
        cc = (uint32_t)eng->expr_io[3];                                                                       \
    }                                                                                                         \
    WFX_NEXT;
    x_cold0:
        WFX_DO_COLD(0u)
    x_cold1:
        WFX_DO_COLD(1u)
    x_cold2:
        WFX_DO_COLD(2u)

    x_bad:
        wf_fail_cold(eng, "predecoded expression reached no operation");
    x_ret:
        eng->mop_count = mc;
        result = (WfExprOut){ .v = vtop, .next_p = b->t0 + b->end[last], .cc = cc };
    }
    return result;
}

// ---------------------------------------------------------------------------------------------------------------------
// Driver.

static uint32_t wfx_mode = 0xffu; // 0 off, 1 on, 2 lower every function both ways and compare
static uint32_t wfx_batch_tok = 8192u;
static bool wfx_active;
static uint32_t wfx_stat[4]; // functions and tokens evaluated here, functions and tokens left to the scalar evaluator
static uint32_t wfx_diffs;
static bool wfx_report;

static void wfx_init(void)
{
    const char* const m = getenv("BUSTER_WF_EXEC");
    const char* const t = getenv("BUSTER_WF_BATCH_TOK");
    wfx_mode = m != NULL ? (uint32_t)atoi(m) : 0u;
    wfx_report = wfx_mode == 2u || getenv("BUSTER_WF_EXEC_REPORT") != NULL;
    wfx_batch_tok = t != NULL ? (uint32_t)atoi(t) : wfx_batch_tok;
    wfx_batch_tok = wfx_batch_tok > WFX_MAX_TOK - 128u ? WFX_MAX_TOK - 128u : (wfx_batch_tok & ~63u);
    if (wfx_mode != 0u)
    {
        const size_t huge = (size_t)2u << 20;
        const size_t size = (sizeof(WfxCtx) + huge - 1u) & ~(huge - 1u);
        uint8_t* const raw = mmap(NULL, size + huge, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (raw == MAP_FAILED)
        {
            wfx_mode = 0u;
        }
        else
        {
            uint8_t* const at = (uint8_t*)(((uintptr_t)raw + huge - 1u) & ~(uintptr_t)(huge - 1u));
            (void)madvise(at, size, MADV_HUGEPAGE);
            wfx_g = (WfxCtx*)(void*)at;
        }
    }
}

// The words of the jobs [i, n) that fit one batch; returns how many.
static uint32_t wfx_parse(WfEngine* eng, const WfFnJob* jobs, uint32_t i, uint32_t n)
{
    WfxCtx* const b = wfx_g;
    const WfTile* const tile = eng->tile;
    const uint32_t t0 = jobs[i].body_start & ~63u;
    uint32_t cnt = 0u;
    while (i + cnt < n && cnt < WFX_MAX_FN && jobs[i + cnt].body_end + 65u - t0 <= wfx_batch_tok)
    {
        b->fn[cnt] = (WfxFn){ .s = jobs[i + cnt].body_start - t0, .e = jobs[i + cnt].body_end - t0 };
        cnt += 1u;
    }
    if (cnt != 0u)
    {
        b->t0 = t0;
        b->n = (b->fn[cnt - 1u].e + 64u) & ~63u;
        b->data = tile->data + t0;
        b->pdep = tile->paren_depth + t0;
        // Functions with a kind the grammar does not read stay out of the parse.
        const uint8_t* const tk = tile->kind + t0;
        const __m512i d0 = wfb_ld(wfb_td);
        const __m512i d1 = wfb_ld(wfb_td + 64);
        memset(b->live, 0, ((size_t)(b->n >> 6) + 2u) * sizeof(uint64_t));
        for (uint32_t k = 0u; k < cnt; k += 1u)
        {
            WfxFn* const f = &b->fn[k];
            const uint32_t w0 = f->s >> 6;
            const uint32_t w1 = f->e >> 6;
            uint64_t rare = 0u;
            for (uint32_t w = w0; w <= w1; w += 1u)
            {
                uint64_t in = w == w0 ? ~UINT64_C(0) << (f->s & 63u) : ~UINT64_C(0);
                in = w == w1 ? in & (~UINT64_C(0) >> (63u - (f->e & 63u))) : in;
                const __m512i kv = _mm512_loadu_si512((const void*)(tk + ((size_t)w << 6)));
                rare |= in & ((uint64_t)_mm512_test_epi8_mask(_mm512_permutex2var_epi8(d0, kv, d1), _mm512_set1_epi8(1 << 1)) | (uint64_t)_mm512_movepi8_mask(kv));
            }
            f->bad = (uint32_t)(rare != 0u);
            for (uint32_t w = w0; w <= w1 && rare == 0u; w += 1u)
            {
                uint64_t in = w == w0 ? ~UINT64_C(0) << (f->s & 63u) : ~UINT64_C(0);
                in = w == w1 ? in & (~UINT64_C(0) >> (63u - (f->e & 63u))) : in;
                b->live[w] |= in;
            }
        }
        wfb_planes(b, tk);
        wfb_typedefs(b, eng->binds);
        wfx_grammar(b);
        wfb_extents(b);
        wfx_ranks(b);
        wfx_words(b);
        for (uint32_t k = 0u; k < cnt; k += 1u)
        {
            WfxFn* const f = &b->fn[k];
            uint64_t bad = 0u;
            for (uint32_t w = f->s >> 6; w <= f->e >> 6 && f->bad == 0u; w += 1u)
            {
                uint64_t in = w == f->s >> 6 ? ~UINT64_C(0) << (f->s & 63u) : ~UINT64_C(0);
                in = w == f->e >> 6 ? in & (~UINT64_C(0) >> (63u - (f->e & 63u))) : in;
                bad |= b->badw[w] & in;
            }
            f->bad |= (uint32_t)(bad != 0u || b->depth[f->s] != 0u || b->depth[f->e] != 0u);
        }
    }
    return cnt;
}

// The words of one function, for BUSTER_WF_EXEC_DUMP=name.
static void wfx_dump(const WfEngine* eng, const WfFnJob* job)
{
    const WfxCtx* const b = wfx_g;
    const char* const dn = getenv("BUSTER_WF_EXEC_DUMP");
    if (dn != NULL && strlen(dn) == eng->ident_str_len[job->name_id] && memcmp(dn, wf_ident_ptr(eng, job->name_id), strlen(dn)) == 0)
    {
        const uint32_t s = job->body_start - b->t0;
        const uint32_t e = job->body_end - b->t0;
        for (uint32_t r = b->base[s]; r < b->base[e]; r += 1u)
        {
            const uint64_t w = b->op[r];
            const uint32_t t = (uint32_t)w & 0xffffu;
            const uint32_t k = b->kind[t];
            fprintf(stderr, "  r%-5u t%-5u class %-2u leaves %u next +%u %s%s%s%s%s l%u r%u end %u kind %u %.*s\n", r, t, ((uint32_t)w >> 16) & 31u, ((uint32_t)w >> 21) & 3u,
                    1u + (((uint32_t)w >> 24) & 3u), (w & WFX_F_PUSH) != 0u ? "push " : "", (w & WFX_F_ROOT) != 0u ? "root " : "", (w & WFX_F_CHAIN) != 0u ? "chain " : "",
                    (w & WFX_F_DST) != 0u ? "dst " : "", (w & WFX_F_TAKEN) != 0u ? "taken " : "", (uint32_t)(w >> 32) & 0xffffu, (uint32_t)(w >> 48),
                    (w & WFX_F_ROOT) != 0u ? b->end[r] : 0u, k, k == WF_TOK_IDENT ? (int)eng->ident_str_len[b->data[t]] : 0,
                    k == WF_TOK_IDENT ? (const char*)wf_ident_ptr(eng, b->data[t]) : "");
        }
    }
}

static void wfx_print_mop(const char* tag, uint64_t m)
{
    const uint32_t lo = (uint32_t)m;
    fprintf(stderr, "    %s op%-3u sz%u d%-2u s%-2u aux%-2u fl%x imm %d\n", tag, lo & 63u, (lo >> 6) & 3u, (lo >> 8) & 15u, (lo >> 12) & 15u, (lo >> 16) & 15u, (lo >> 20) & 15u, (int32_t)(m >> 32));
}

// Lowers a function with the predecoded evaluator, puts the engine back, lowers it again with the scalar one and
// compares the two runs of mops, labels up to renaming.
static void wfx_shadow(WfEngine* eng, const WfFnJob* job)
{
    static uint64_t* mine;
    static uint32_t* map;
    if (mine == NULL)
    {
        mine = malloc((size_t)BUSTER_WF_MOP_RING_CAP * 2u * sizeof(uint64_t));
        map = malloc((size_t)BUSTER_WF_MAX_LABELS * 2u * sizeof(uint32_t));
    }
    wf_flush_and_patch_tile(eng);
    const uint32_t rodata0 = eng->rodata_used;
    const uint32_t gen0 = eng->flush_gen;
    const WfBind fb = eng->binds[job->name_id];
    wfx_dump(eng, job);
    wfx_active = true;
    wf_lower_function(eng, job->name_id, job->ret_ty, job->fn_flags, job->body_start, job->body_end);
    wfx_active = false;
    const uint32_t n = eng->mop_count;
    if (eng->flush_gen == gen0)
    {
        memcpy(mine, eng->mops, (size_t)n * sizeof(uint64_t));
        const uint32_t rodata1 = eng->rodata_used;
        eng->mop_count = 0u;
        eng->rodata_used = rodata0;
        eng->fn_fixup_count = 0u;
        eng->patch_count = 0u;
        eng->raw_reloc_count = 0u;
        wf_set_bind(eng, job->name_id, fb);
        wf_lower_function(eng, job->name_id, job->ret_ty, job->fn_flags, job->body_start, job->body_end);
        const uint32_t sn = eng->mop_count;
        memset(map, 0, (size_t)BUSTER_WF_MAX_LABELS * 2u * sizeof(uint32_t));
        uint32_t y = 0u;
        bool same = eng->flush_gen != gen0 || (sn == n && rodata1 == eng->rodata_used);
        for (; y < sn && y < n && eng->flush_gen == gen0; y += 1u)
        {
            const uint64_t want = eng->mops[y];
            const uint64_t got = mine[y];
            const bool lbl = (((uint32_t)want >> 20) & (BUSTER_WF_MOP_FLAG_LABEL | BUSTER_WF_MOP_FLAG_BRANCH)) != 0u;
            // A static local gets another symbol in the second run.
            const bool reloc = (((uint32_t)want >> 20) & BUSTER_WF_MOP_FLAG_RELOC) != 0u && ((uint32_t)want & 0x3fu) == WF_MOP_LEA_RIP;
            bool eq = lbl || reloc ? (uint32_t)want == (uint32_t)got : want == got;
            if (lbl && eq)
            {
                const uint32_t wl = (uint32_t)(want >> 32) & (BUSTER_WF_MAX_LABELS - 1u);
                const uint32_t gl = (uint32_t)(got >> 32) & (BUSTER_WF_MAX_LABELS - 1u);
                eq = map[wl] == 0u && map[BUSTER_WF_MAX_LABELS + gl] == 0u ? true : (map[wl] == gl + 1u && map[BUSTER_WF_MAX_LABELS + gl] == wl + 1u);
                map[wl] = gl + 1u;
                map[BUSTER_WF_MAX_LABELS + gl] = wl + 1u;
            }
            if (!eq)
            {
                same = false;
                break;
            }
        }
        if (!same)
        {
            wfx_diffs += 1u;
            fprintf(stderr, "DIFF %.*s tokens %u..%u: mop %u of %u (mine %u) rodata %u %u\n", (int)eng->ident_str_len[job->name_id], (const char*)wf_ident_ptr(eng, job->name_id),
                    job->body_start - wfx_g->t0, job->body_end - wfx_g->t0, y, sn, n, rodata1, eng->rodata_used);
            for (uint32_t k = y > 6u ? y - 6u : 0u; k < y + 6u && k < sn; k += 1u)
            {
                wfx_print_mop(k == y ? "want>" : "want ", eng->mops[k]);
            }
            for (uint32_t k = y > 6u ? y - 6u : 0u; k < y + 6u && k < n; k += 1u)
            {
                wfx_print_mop(k == y ? "mine>" : "mine ", mine[k]);
            }
        }
    }
}

// Before job i of the queue is lowered: parses the next batch when i starts one, and says which evaluator job i uses.
static void wfx_before(WfEngine* eng, const WfFnJob* jobs, uint32_t i, uint32_t n, uint32_t* from, uint32_t* to)
{
    if (i >= *to)
    {
        *from = i;
        *to = i + wfx_parse(eng, jobs, i, n);
    }
    const bool in = i < *to && wfx_g->fn[i - *from].bad == 0u;
    wfx_active = in;
    const uint32_t k = in ? 0u : 2u;
    wfx_stat[k] += 1u;
    wfx_stat[k + 1u] += jobs[i].body_end - jobs[i].body_start;
}

BUSTER_WF_HOT_BE_PM
static WfExprOut wf_eval_expr(WfEngine* eng, uint32_t p, uint32_t d_osp)
{
    WfExprOut result;
    if (wfx_active)
    {
        result = wfx_expr(eng, p, d_osp);
    }
    else
    {
        result = wf_eval_expr_scalar(eng, p, d_osp);
    }
    return result;
}
