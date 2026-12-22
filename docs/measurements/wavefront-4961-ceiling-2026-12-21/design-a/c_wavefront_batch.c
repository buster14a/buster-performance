// Batch body lowering (#4961): a tile's queued function bodies are parsed by data-parallel passes into postfix node
// records, scheduled by (height, class), and lowered by one straight-line kernel per class. No dispatch depends on the
// program's operation sequence, which a one-pass compile mispredicts at 0.5 to 0.64 per operation.
//
// The machine ops are exactly those of wf_lower_function: every rule here mirrors the scalar evaluator's, rare forms
// call its cold helpers with the mop cursor pointed at an arena, and functions with constructs this file does not
// model go to wf_lower_function itself.
//
// Passes: parse (planes, grammar, extents, calls, ranks, slots) -> walk (scopes, homes, leaf values, call plans) ->
// control flow (labels and jumps) -> attributes (value-stack slot and destination) -> heights and sort -> kernels ->
// fix-ups -> commit into the mop ring.

#define WFB_MAX_TOK 32768u
#define WFB_PAD 256u
#define WFB_MAX_FN 512u
#define WFB_MAX_NODE (WFB_MAX_TOK + 256u)
#define WFB_MAX_SLOT (WFB_MAX_TOK * 2u)
#define WFB_ARENA (WFB_MAX_TOK * 4u)
#define WFB_CALL_ARGS 8u
#define WFB_KEYS 256u
#define WFB_KSTRIDE 28u
#define WFB_INLINE static inline __attribute__((always_inline))
#define WFB_NOINLINE static __attribute__((noinline))

enum WfbClass
{
    WFB_C_NONE = 0,
    // Leaves.
    WFB_C_ID,
    WFB_C_INT,
    WFB_C_LIT,   // string, wide integer, floating constant
    WFB_C_DNAME, // declared name with an initializer
    WFB_C_SIZET, // sizeof(type), at its closing paren
    WFB_C_CTL,   // a token that may emit labels or jumps
    WFB_C_HS,    // first token of a declaration statement: holds what the scalar path emits for it
    // Own nodes with operands.
    WFB_C_ARG,
    WFB_C_MEMB,
    WFB_C_INDEX,
    WFB_C_CALL,
    WFB_C_POST,
    WFB_C_SCPUSH,
    WFB_C_QPUSH,
    WFB_C_CPUSH,
    WFB_C_COND,
    // Reducers with two operands.
    WFB_C_ASG,
    WFB_C_CASG,
    WFB_C_ALU,
    WFB_C_CMP,
    WFB_C_SHIFT,
    WFB_C_DIV,
    WFB_C_SCRED,
    WFB_C_TRED,
    WFB_C_INIT,
    // Reducers with one operand.
    WFB_C_NEG, // - ~ +
    WFB_C_LNOT,
    WFB_C_DEREF,
    WFB_C_ADDR,
    WFB_C_PRE,
    WFB_C_CAST,
    WFB_C_SIZEOF,
    WFB_C_RETURN,
    WFB_C_COUNT,
};
#define WFB_FIRST_OP WFB_C_ARG
#define WFB_FIRST_INFIX WFB_C_ASG
#define WFB_FIRST_UNARY WFB_C_NEG
_Static_assert((uint32_t)WFB_C_COUNT - (uint32_t)WFB_FIRST_OP <= WFB_KSTRIDE, "a schedule key holds every operator class");

// Mop slots a node may fill without the arena.
static const uint8_t wfb_nslot[64] __attribute__((aligned(64))) = {
    [WFB_C_ID] = 1u,
    [WFB_C_LIT] = 1u,
    [WFB_C_CTL] = 2u,
    [WFB_C_HS] = 1u,
    [WFB_C_ARG] = 3u,
    [WFB_C_MEMB] = 1u,
    [WFB_C_INDEX] = 4u,
    [WFB_C_CALL] = 8u,
    [WFB_C_POST] = 4u,
    [WFB_C_SCPUSH] = 3u,
    [WFB_C_QPUSH] = 3u,
    [WFB_C_CPUSH] = 3u,
    [WFB_C_COND] = 3u,
    [WFB_C_ASG] = 3u,
    [WFB_C_CASG] = 4u,
    [WFB_C_ALU] = 2u,
    [WFB_C_CMP] = 3u,
    [WFB_C_SHIFT] = 2u,
    [WFB_C_DIV] = 1u,
    [WFB_C_SCRED] = 4u,
    [WFB_C_TRED] = 2u,
    [WFB_C_INIT] = 3u,
    [WFB_C_NEG] = 2u,
    [WFB_C_LNOT] = 3u,
    [WFB_C_DEREF] = 1u,
    [WFB_C_ADDR] = 1u,
    [WFB_C_PRE] = 3u,
    [WFB_C_CAST] = 2u,
    [WFB_C_RETURN] = 3u,
};

// A slot whose low dword has this bit names a run of mops in the arena: count in the low bits, start in the high dword.
#define WFB_OVF UINT64_C(0x80000000)
#define WFB_NO_PEND 0xffffu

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

typedef struct WfbFn
{
    uint32_t job;
    uint32_t s; // token of the opening brace, batch-relative
    uint32_t e; // token of the closing brace
    uint32_t r0; // rank range
    uint32_t r1;
    uint32_t ds[2]; // index ranges of the token lists
    uint32_t lf[2];
    uint32_t cl[2];
    uint32_t ct[2];
    uint32_t ix[2];
    uint32_t st[2];
    uint32_t se[2];
    uint32_t co[2];
    uint32_t rd[2];
    uint32_t qu[2];
    uint32_t cm[2];
    uint32_t used_callee;
    uint32_t peak_callee;
    int32_t next_slot;
    int32_t next_slot0;
    uint32_t rodata0;
    uint32_t rodata1;
    uint32_t start_lbl;
    uint32_t epi_lbl;
    uint32_t end_lbl;
    uint32_t pm0; // parameter moves in the arena
    uint32_t pmn;
    uint32_t goto_pos; // first goto or label
    uint8_t bad;
    uint8_t why;
} WfbFn;

typedef struct WfbCall
{
    uint32_t id;
    uint16_t open;
    uint16_t close;
    uint16_t psep;
    uint8_t nargs;
    uint8_t leaf; // mask of leaf arguments
    uint8_t nl;   // count of others
    uint8_t first_nl;
    uint8_t full;
    int32_t slot[WFB_CALL_ARGS];
    uint16_t end[WFB_CALL_ARGS];
    WfBind bv;
} WfbCall;

// A for step's mops leave their place in the header for the end of the loop; a second kind of marker names them there.
typedef struct WfbStep
{
    uint32_t r0;
    uint32_t r1;
    uint32_t start;
    uint32_t n;
} WfbStep;
#define WFB_OVF_STEP UINT64_C(0x40000000)

typedef struct WfbCtx
{
    uint32_t t0; // tile token of batch token 0, a multiple of 64
    uint32_t n;  // tokens, a multiple of 64
    uint32_t nn;
    uint32_t nslots;
    uint32_t narena;
    uint32_t longs;
    uint32_t fars;
    uint32_t nrd;
    uint32_t now;
    uint32_t nlf;
    uint32_t ncal;
    uint32_t ncma;
    uint32_t nixo;
    uint32_t nszt;
    uint32_t nsze;
    uint32_t nds;
    uint32_t nct;
    uint32_t ncto;
    uint32_t nquo;
    uint32_t nop;
    uint32_t ngl;
    uint32_t nstep;
    uint32_t nfn;
    const uint8_t* bdep;
    const uint8_t* pdep;
    const uint32_t* data;
    uint8_t* mins[6];
    uint32_t bucket[WFB_KEYS + 1u];

    uint8_t kind_pad[64] __attribute__((aligned(64)));
    uint8_t kind[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint64_t live[WFB_MAX_TOK / 64u + 8u] __attribute__((aligned(64)));
    uint64_t tdm[WFB_MAX_TOK / 64u + 8u] __attribute__((aligned(64)));
    uint64_t badw[WFB_MAX_TOK / 64u + 8u] __attribute__((aligned(64)));
    uint64_t begin[WFB_MAX_TOK / 64u + 8u] __attribute__((aligned(64)));
    WfbPlanes pl[WFB_MAX_TOK / 64u + 2u] __attribute__((aligned(64)));
    uint8_t depth[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint8_t lbp[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint8_t rbp[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint8_t ocls[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint8_t rcls[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint8_t off[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint8_t minb[5][WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t base[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t cidx[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64))); // call number by closer token
    uint16_t lt[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));   // commas: previous separator or opener
    uint16_t iop[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));  // index closers: opener
    uint16_t rd[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t re[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t ow[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t lf[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t cal[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t cma[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t ixo[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t ixe[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t cand[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t szt[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t sze[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t dst[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t ct[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t cto[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));
    uint16_t quo[WFB_MAX_TOK + WFB_PAD] __attribute__((aligned(64)));

    uint32_t rec[WFB_MAX_NODE + 128u] __attribute__((aligned(64))); // token | class << 16 | left distance << 24
    uint32_t sb[WFB_MAX_NODE + 128u] __attribute__((aligned(64)));  // first mop slot
    uint8_t nh_pad[64] __attribute__((aligned(64)));
    uint8_t nh[WFB_MAX_NODE + 128u] __attribute__((aligned(64)));
    uint8_t at[WFB_MAX_NODE + 128u] __attribute__((aligned(64)));  // slot | root << 3 | destination << 4
    uint8_t cc[WFB_MAX_NODE + 128u] __attribute__((aligned(64)));  // condition the node's last mop left, 0 none
    uint32_t ccp[WFB_MAX_NODE + 128u] __attribute__((aligned(64))); // where that mop is (slots, then arena)
    uint64_t val_pad[8] __attribute__((aligned(64)));
    uint64_t val[WFB_MAX_NODE + 128u] __attribute__((aligned(64)));
    uint8_t key[WFB_MAX_NODE + 128u] __attribute__((aligned(64)));
    uint16_t ops[WFB_MAX_NODE + 128u] __attribute__((aligned(64)));
    uint16_t order[WFB_MAX_NODE + 128u] __attribute__((aligned(64)));
    uint16_t gl[WFB_MAX_NODE + 128u] __attribute__((aligned(64))); // leaves that emit
    uint64_t m[WFB_MAX_SLOT + WFB_ARENA + 1024u] __attribute__((aligned(64))); // slots, then the arena
    uint16_t pend[WFB_MAX_NODE + 128u] __attribute__((aligned(64))); // nearest left operand held while a node is evaluated
    uint16_t wc[WFB_MAX_TOK / 64u + 8u][16] __attribute__((aligned(64))); // list lengths before each word of tokens
    WfbCall call[WFB_MAX_TOK / 4u];
    WfbStep step[4096];
    WfbFn fn[WFB_MAX_FN];
} WfbCtx;

static WfbCtx* wfb_g;

#if WFB_PROF
enum WfbProf
{
    WFB_T_LIVE = 0, WFB_T_PLANES, WFB_T_TYPEDEFS, WFB_T_GRAMMAR, WFB_T_EXTENTS, WFB_T_CALLS, WFB_T_RANKS, WFB_T_ZERO, WFB_T_WALK, WFB_T_CONTROL, WFB_T_LINKS,
    WFB_T_ATTRS, WFB_T_SYM, WFB_T_HEIGHTS, WFB_T_SORT, WFB_T_LEAF, WFB_T_KERNELS, WFB_T_FIXUPS, WFB_T_COMMIT, WFB_T_SCALAR, WFB_T_OTHER, WFB_T_COUNT,
};
static const char* const wfb_prof_names[WFB_T_COUNT] = {
    "live", "planes", "typedefs", "grammar", "extents", "calls", "ranks", "zero", "walk", "control", "links", "attrs", "sym", "heights", "sort", "leaf", "kernels", "fixups",
    "commit", "scalar", "other"};
static uint64_t wfb_prof_sum[WFB_T_COUNT];
static uint64_t wfb_prof_class[64];
static uint64_t wfb_prof_class_n[64];
static uint64_t wfb_prof_class_calls[64];
static uint64_t wfb_prof_last;
static uint64_t wfb_prof_groups;
static uint64_t wfb_prof_parsed;
#define WFB_TICK(t)                                              \
    do                                                           \
    {                                                            \
        const uint64_t wfb_now = __rdtsc();                      \
        wfb_prof_sum[t] += wfb_now - wfb_prof_last;              \
        wfb_prof_last = wfb_now;                                 \
    } while (0)
#else
#define WFB_TICK(t) ((void)0)
#endif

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

// RARE: kinds whose functions go to the scalar path whole.
static const uint8_t wfb_td[128] __attribute__((aligned(64))) = {
    [WF_TOK_LBRACE] = 1u << 0,
    [WF_TOK_SPELL] = 1u << 1,
    [WF_TOK_KW_FLOAT128] = 1u << 1,
    [WF_TOK_KW_TYPEDEF ... WF_TOK_KW_EXTERN] = 1u << 1,
    [WF_TOK_KW_INLINE] = 1u << 1,
    [WF_TOK_KW_SWITCH ... WF_TOK_KW_DEFAULT] = 1u << 1,
    [WF_TOK_KW_AUTO] = 1u << 1,
    [WF_TOK_KW_ALIGNOF ... WF_TOK_KW_BUILTIN_BSWAP64] = 1u << 1,
    [WF_TOK_STR] = (1u << 2) | (1u << 3),
    [WF_TOK_INT64 ... WF_TOK_FLOAT] = 1u << 2,
    [WF_TOK_KW_WHILE] = 1u << 4,
    [WF_TOK_KW_DO] = 1u << 4,
    [WF_TOK_KW_BREAK ... WF_TOK_KW_CONTINUE] = 1u << 4,
    [WF_TOK_KW_GOTO] = 1u << 4,
};

enum WfbGroup
{
    WFB_G_NONE = 0, WFB_G_ID, WFB_G_INT, WFB_G_LIT, WFB_G_RP, WFB_G_RK, WFB_G_LB, WFB_G_SEMI, WFB_G_RB, WFB_G_COMMA, WFB_G_COLON,
    WFB_G_QUEST, WFB_G_BNOT, WFB_G_LNOT, WFB_G_EQ, WFB_G_OPASG, WFB_G_LOR, WFB_G_LAND, WFB_G_BOR, WFB_G_BXOR, WFB_G_AMP, WFB_G_EQNE,
    WFB_G_REL, WFB_G_SHIFT, WFB_G_PLUS, WFB_G_STAR, WFB_G_DIVMOD, WFB_G_INC, WFB_G_RETURN, WFB_G_SIZEOF, WFB_G_CTL,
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
    [WF_TOK_KW_RETURN] = WFB_G_RETURN,
    [WF_TOK_KW_SIZEOF] = WFB_G_SIZEOF,
    [WF_TOK_KW_WHILE] = WFB_G_CTL,
    [WF_TOK_KW_DO] = WFB_G_CTL,
    [WF_TOK_KW_BREAK ... WF_TOK_KW_CONTINUE] = WFB_G_CTL,
    [WF_TOK_KW_GOTO] = WFB_G_CTL,
};

// Tables by (group | context << 5). Contexts: 0 value or infix; 1 prefix, member, control paren, statement colon, control
// semicolon; 2 declared name, initializer, cast paren, condition semicolon; 3 no node (types, declarators, labels).
#define WFB_X1(g) ((g) + 32)
#define WFB_X2(g) ((g) + 64)
#define WFB_X3(g) ((g) + 96)
static const uint8_t wfb_oc[128] __attribute__((aligned(64))) = {
    [WFB_G_ID] = WFB_C_ID,
    [WFB_X1(WFB_G_ID)] = WFB_C_MEMB,
    [WFB_X2(WFB_G_ID)] = WFB_C_DNAME,
    [WFB_G_INT] = WFB_C_INT,
    [WFB_G_LIT] = WFB_C_LIT,
    [WFB_X1(WFB_G_RP)] = WFB_C_COND,
    [WFB_G_RK] = WFB_C_INDEX,
    [WFB_X1(WFB_G_SEMI)] = WFB_C_CTL,
    [WFB_X2(WFB_G_SEMI)] = WFB_C_COND,
    [WFB_G_RB] = WFB_C_CTL,
    [WFB_G_COLON] = WFB_C_CPUSH,
    [WFB_X1(WFB_G_COLON)] = WFB_C_CTL,
    [WFB_G_QUEST] = WFB_C_QPUSH,
    [WFB_G_LOR] = WFB_C_SCPUSH,
    [WFB_G_LAND] = WFB_C_SCPUSH,
    [WFB_G_INC] = WFB_C_POST,
    [WFB_G_RETURN] = WFB_C_CTL,
    [WFB_G_CTL] = WFB_C_CTL,
};
static const uint8_t wfb_rc[128] __attribute__((aligned(64))) = {
    [WFB_X2(WFB_G_RP)] = WFB_C_CAST,
    [WFB_G_COLON] = WFB_C_TRED,
    [WFB_G_BNOT] = WFB_C_NEG,
    [WFB_X1(WFB_G_BNOT)] = WFB_C_NEG,
    [WFB_G_LNOT] = WFB_C_LNOT,
    [WFB_X1(WFB_G_LNOT)] = WFB_C_LNOT,
    [WFB_G_EQ] = WFB_C_ASG,
    [WFB_X2(WFB_G_EQ)] = WFB_C_INIT,
    [WFB_G_OPASG] = WFB_C_CASG,
    [WFB_G_LOR] = WFB_C_SCRED,
    [WFB_G_LAND] = WFB_C_SCRED,
    [WFB_G_BOR] = WFB_C_ALU,
    [WFB_G_BXOR] = WFB_C_ALU,
    [WFB_G_AMP] = WFB_C_ALU,
    [WFB_X1(WFB_G_AMP)] = WFB_C_ADDR,
    [WFB_G_EQNE] = WFB_C_CMP,
    [WFB_G_REL] = WFB_C_CMP,
    [WFB_G_SHIFT] = WFB_C_SHIFT,
    [WFB_G_PLUS] = WFB_C_ALU,
    [WFB_X1(WFB_G_PLUS)] = WFB_C_NEG,
    [WFB_G_STAR] = WFB_C_ALU,
    [WFB_X1(WFB_G_STAR)] = WFB_C_DEREF,
    [WFB_G_DIVMOD] = WFB_C_DIV,
    [WFB_X1(WFB_G_INC)] = WFB_C_PRE,
    [WFB_X1(WFB_G_RETURN)] = WFB_C_RETURN,
    [WFB_X1(WFB_G_SIZEOF)] = WFB_C_SIZEOF,
};
static const uint8_t wfb_lb[128] __attribute__((aligned(64))) = {
    [0 ... 127] = 255u,
    [WFB_G_RP] = 0u,
    [WFB_X1(WFB_G_RP)] = 0u,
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
// Added to depth * 16: openers look for their closer one level in; casts and ternary colons sit one level in themselves.
static const uint8_t wfb_rb[128] __attribute__((aligned(64))) = {
    [WFB_G_NONE] = 16u,
    [WFB_X1(WFB_G_NONE)] = 16u,
    [WFB_X2(WFB_G_NONE)] = 16u,
    [WFB_X3(WFB_G_NONE)] = 16u,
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

WFB_INLINE __m512i wfb_ld(const void* t)
{
    return _mm512_load_si512(t);
}

WFB_INLINE uint64_t wfb_scan(uint64_t m, uint64_t c, unsigned char* carry)
{
    WfbU64 s;
    *carry = _addcarry_u64(*carry, m, c, &s);
    return (uint64_t)s & ~c;
}

WFB_INLINE uint64_t wfb_span(uint64_t start, uint64_t end, unsigned char* borrow)
{
    WfbU64 s;
    *borrow = _subborrow_u64(*borrow, end, start, &s);
    return (uint64_t)s;
}

WFB_INLINE uint64_t wfb_prev(uint64_t m, uint64_t* carry)
{
    const uint64_t r = (m << 1) | *carry;
    *carry = m >> 63;
    return r;
}

WFB_INLINE __m512i wfb_scan8(__m512i v)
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

WFB_INLINE uint32_t wfb_emit_pos(uint16_t* out, uint32_t n, uint64_t m, uint32_t base)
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

WFB_INLINE uint32_t wfb_emit_few(uint16_t* out, uint32_t n, uint64_t m, uint32_t base)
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
WFB_NOINLINE void wfb_planes(WfbCtx* restrict b, const uint8_t* restrict tk)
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
    memset(b->kind + b->n, 0, WFB_PAD);
}

#define WFB_NX(i) ((c->w[i] >> 1) | (d->w[i] << 63))

// Which `( ident` tokens name a type: the only identifiers the parse must look up.
WFB_NOINLINE void wfb_typedefs(WfbCtx* restrict b, const WfBind* restrict binds)
{
    const uint32_t blocks = b->n >> 6;
    uint32_t nc = 0u;
    uint64_t p_lp = 0u;
    for (uint32_t w = 0u; w < blocks; w += 1u)
    {
        const WfbPlanes* const c = &b->pl[w];
        const WfbPlanes* const d = &b->pl[w + 1u];
        const uint64_t m = c->w[WFB_PA_ID] & wfb_prev(c->w[WFB_PA_LP], &p_lp) & (WFB_NX(WFB_PA_RP) | WFB_NX(WFB_PB_ST) | WFB_NX(WFB_PA_TK));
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

typedef struct WfbGram
{
    uint64_t p_id, p_ct, p_for, p_fro, p_end, p_dsp, p_oe, p_mb, p_sz, p_str, p_cd, p_lab, p_goto, p_eq, p_cast, p_lp, p_un, p_s1;
    unsigned char c_ty, b_ty, c_ct, c_ds, b_ds, c_dc, b_dc, c_sz, c_fd, b_fd, c_case, c_q, c_ub, c_f1, c_fh;
} WfbGram;

enum WfbList
{
    WFB_L_RD = 0,
    WFB_L_LF,
    WFB_L_CT,
    WFB_L_CAL,
    WFB_L_CMA,
    WFB_L_IXO,
    WFB_L_SZT,
    WFB_L_SZE,
    WFB_L_DST,
    WFB_L_CTO,
    WFB_L_QUO,
};

// The grammar on 64-bit words, then classes and binding keys per token.
WFB_NOINLINE void wfb_grammar(WfbCtx* restrict b)
{
    const uint8_t* const kind = b->kind;
    const uint32_t blocks = b->n >> 6;
    WfbGram s;
    memset(&s, 0, sizeof(s));
    uint32_t nrd = 0u;
    uint32_t now = 0u;
    uint32_t nlf = 0u;
    uint32_t ncal = 0u;
    uint32_t ncma = 0u;
    uint32_t nixo = 0u;
    uint32_t nszt = 0u;
    uint32_t nsze = 0u;
    uint32_t nds = 0u;
    uint32_t nct = 0u;
    uint32_t ncto = 0u;
    uint32_t nquo = 0u;
    __m512i depth0 = _mm512_setzero_si512();
    for (uint32_t w = 0u; w < blocks; w += 1u)
    {
        const uint32_t p = w << 6;
        const WfbPlanes* const c = &b->pl[w];
        const WfbPlanes* const d = &b->pl[w + 1u];
        _mm256_store_si256((__m256i*)(void*)b->wc[w], _mm256_setr_epi16((short)nrd, (short)nlf, (short)nct, (short)ncal, (short)ncma, (short)nixo, (short)nszt,
                                                                       (short)nsze, (short)nds, (short)ncto, (short)nquo, 0, 0, 0, 0, 0));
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

        // Statement beginnings; declarations; declarators end at `=`, `;` or a top-level comma.
        const uint64_t fro = lp & wfb_prev(c->w[WFB_PC_FOR], &s.p_for);
        const uint64_t ends = term | ctc | stcol | fro;
        const uint64_t beg = wfb_prev(ends, &s.p_end);
        const uint64_t dst = beg & (tk | (id & (WFB_NX(WFB_PA_ID) | WFB_NX(WFB_PB_ST) | WFB_NX(WFB_PA_TK))));
        const uint64_t dse = wfb_scan(dst, ~sm, &s.c_ds) & sm;
        const uint64_t dsm = wfb_span(dst, dse, &s.b_ds);
        uint64_t d0 = p0;
        uint64_t fs1 = 0u; // first semicolon of a for header
        uint64_t fs2 = 0u; // second
        if (BUSTER_UNLIKELY((fro | s.p_fro | (uint64_t)s.c_fd | (uint64_t)s.b_fd | (uint64_t)s.c_f1 | (uint64_t)s.c_fh) != 0u))
        {
            // The declarators of `for (int i = 0, n = 5;` are separated one paren in.
            const uint64_t p1 = (uint64_t)_mm512_cmpeq_epi8_mask(pdv, _mm512_set1_epi8(1));
            const uint64_t fdst = dst & wfb_prev(fro, &s.p_fro);
            const uint64_t fdse = wfb_scan(fdst, ~sm, &s.c_fd) & sm;
            d0 |= p1 & wfb_span(fdst, fdse, &s.b_fd);
            const uint64_t fsm = sm & p1;
            fs1 = wfb_scan(fro, ~fsm, &s.c_f1) & fsm;
            fs2 = fsm & ~fs1;
            (void)wfb_scan(fro, ~ctc, &s.c_fh); // the header may go on in the next word
        }
        const uint64_t dsp = cm & dsm & d0;
        const uint64_t dbg = dst | wfb_prev(dsp, &s.p_dsp);
        const uint64_t stop = eq | sm | dsp;
        const uint64_t stp = wfb_scan(dbg, ~stop, &s.c_dc);
        const uint64_t drg = wfb_span(dbg, stp, &s.b_dc);
        const uint64_t ini = stp & eq;
        const uint64_t dnm = drg & id & WFB_NX(WFB_PB_EQ);
        bad |= lb & (dsm | wfb_prev(eq, &s.p_eq) | wfb_prev(tyc | lp, &s.p_cast)); // initializer lists, compound literals, ({

        // The semicolon that ends an unbraced controlled statement may close control frames.
        const uint64_t rbm = br & (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_load_si512((const void*)(kind + p)), _mm512_set1_epi8(WF_TOK_RBRACE));
        const uint64_t un0 = wfb_prev(ctc | (br & ~(lb | rbm)), &s.p_un) & ~lb;
        const uint64_t sm0 = sm & p0;
        const uint64_t ubs = (wfb_scan(un0 & ~sm0, ~sm0, &s.c_ub) & sm0) | (un0 & sm0);
        const uint64_t fcond = fs2 & ~wfb_prev(fs1, &s.p_s1);
        const uint64_t csm = ubs | fs1 | (fs2 & ~fcond);

        // sizeof(type) is a leaf at its paren; sizeof expr a prefix operator.
        uint64_t sze = 0u;
        uint64_t szc = 0u;
        if (BUSTER_UNLIKELY((sz | s.p_sz | (uint64_t)s.c_sz) != 0u))
        {
            const uint64_t szo = tyo & wfb_prev(sz, &s.p_sz);
            szc = wfb_scan(szo, ~rp, &s.c_sz) & rp & ~drg;
            const uint64_t ty = tk | b->tdm[w];
            const uint64_t tyn = d->w[WFB_PA_TK] | b->tdm[w + 1u];
            sze = sz & ~(WFB_NX(WFB_PA_LP) & ((ty >> 2) | (tyn << 62))) & ~drg;
            nszt = wfb_emit_few(b->szt, nszt, szc, p);
            nsze = wfb_emit_few(b->sze, nsze, sze, p);
        }

        // Prefix, infix and postfix readings.
        const uint64_t dead = tyr | drg;
        const uint64_t live = ~dead;
        const uint64_t val = c->w[WFB_PA_VAL];
        const uint64_t oe1 = ((id | val | rp) & ~(dead | ctc | label)) | dnm | szc;
        const uint64_t inc = c->w[WFB_PB_INC];
        const uint64_t post = inc & ((oe1 << 1) | s.p_oe) & live;
        const uint64_t oe2 = oe1 | post;
        const uint64_t poe = (oe2 << 1) | s.p_oe;
        s.p_oe = oe2 >> 63;
        const uint64_t amb = st | c->w[WFB_PB_AM];
        const uint64_t px = (amb | c->w[WFB_PB_PO] | inc) & ~(poe | dead);
        const uint64_t inf = (c->w[WFB_PB_IX] | (eq & ~ini) | (amb & poe)) & live;
        const uint64_t mem = id & wfb_prev(c->w[WFB_PB_MB], &s.p_mb) & live;
        const uint64_t castc = tyc & ~(szc | drg);
        const uint64_t rtx = c->w[WFB_PC_RET] & ~WFB_NX(WFB_PA_SM);
        const uint64_t str = c->w[WFB_PD_STR];
        const uint64_t str2 = str & wfb_prev(str, &s.p_str);
        bad |= c->w[WFB_PC_SC] & ~poe & live; // &&label

        const uint64_t alt1 = px | mem | ctc | stcol | sze | rtx | csm;
        const uint64_t alt2 = dnm | ini | castc | fcond;
        const uint64_t none = (dead & ~(alt2 | term | dsp)) | label | str2;
        const uint64_t x0 = alt1 | none;
        const uint64_t x1 = alt2 | none;
        const uint64_t opens = (lp & ~cto) | lk | quest;
        const uint64_t closes = (rp & ~ctc) | rk | tern;
        b->begin[w] = beg;
        b->badw[w] = bad;

        // Event lists.
        const uint64_t rdm = px | inf | castc | tern | ini | rtx | sze;
        const uint64_t owm = mem | post | ctc | fcond | ((quest | tern | c->w[WFB_PC_SC]) & live);
        const uint64_t lits = val & ~rk;
        const uint64_t lfm = (((id & ~mem) | (lits & ~str2)) & ~(dead | label)) | dnm;
        const uint64_t ctm = ctc | fcond | csm | stcol | c->w[WFB_PD_KW] | (c->w[WFB_PC_RET] & ~rtx) | rbm;
        nrd = wfb_emit_pos(b->rd, nrd, rdm, p);
        now = wfb_emit_pos(b->ow, now, owm, p);
        nlf = wfb_emit_pos(b->lf, nlf, lfm, p);
        nct = wfb_emit_pos(b->ct, nct, ctm, p);
        ncal = wfb_emit_few(b->cal, ncal, lp & poe & live, p);
        ncma = wfb_emit_few(b->cma, ncma, cm & live & ~dsp, p);
        nixo = wfb_emit_few(b->ixo, nixo, lk & live, p);
        nds = wfb_emit_few(b->dst, nds, dst, p);
        ncto = wfb_emit_few(b->cto, ncto, cto, p);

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
        const __m512i oc = _mm512_permutex2var_epi8(wfb_ld(wfb_oc), ix, wfb_ld(wfb_oc + 64));
        _mm512_store_si512((void*)(b->ocls + p), _mm512_mask_mov_epi8(oc, (__mmask64)dst, _mm512_set1_epi8(WFB_C_HS)));
        _mm512_store_si512((void*)(b->rcls + p), _mm512_permutex2var_epi8(wfb_ld(wfb_rc), ix, wfb_ld(wfb_rc + 64)));
        _mm512_store_si512((void*)(b->lbp + p), _mm512_or_si512(dhi, _mm512_permutex2var_epi8(wfb_ld(wfb_lb), ix, wfb_ld(wfb_lb + 64))));
        _mm512_store_si512((void*)(b->rbp + p), _mm512_add_epi8(dhi, _mm512_permutex2var_epi8(wfb_ld(wfb_rb), ix, wfb_ld(wfb_rb + 64))));
        _mm512_store_si512((void*)(b->depth + p), dep);
    }
    b->nrd = nrd;
    b->now = now;
    b->nlf = nlf;
    b->ncal = ncal;
    b->ncma = ncma;
    b->nixo = nixo;
    b->nszt = nszt;
    b->nsze = nsze;
    b->nds = nds;
    b->nct = nct;
    b->ncto = ncto;
    b->nquo = nquo;
    b->rd[nrd] = b->lf[nlf] = b->ct[nct] = b->cal[ncal] = b->cma[ncma] = b->ixo[nixo] = 0xffffu;
    b->szt[nszt] = b->sze[nsze] = b->dst[nds] = b->cto[ncto] = b->quo[nquo] = 0xffffu;
    memset(b->lbp + b->n, 0, WFB_PAD);
    memset(b->depth + b->n, 0, WFB_PAD);
}

// off[i] = distance to the nearest j > i with lbp[j] <= rbp[i], within 64 tokens; 0 when farther or nested deeper than
// the keys hold.
WFB_NOINLINE void wfb_extents(WfbCtx* restrict b)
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

BUSTER_WF_COLD static uint32_t wfb_long_extent(const WfbCtx* b, uint32_t p)
{
    // Full depths: the key's low nibble is the binding power, 255 marks a token that never stops an operator.
    const uint32_t c = b->rcls[p];
    const bool on_closer = c == WFB_C_CAST || c == WFB_C_TRED;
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

WFB_INLINE uint32_t wfb_end_of(WfbCtx* b, uint32_t p)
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

// Calls and their arguments from the extents of openers and commas; the histogram of nodes per token.
WFB_NOINLINE void wfb_calls(WfbCtx* restrict b)
{
    const uint32_t n = b->n;
    uint16_t* const base = b->base;
    b->longs = 0u;
    b->fars = 0u;
    memset(b->cidx, 0, ((size_t)n + 64u) * sizeof(uint16_t));
    for (uint32_t p = 0u; p < n; p += 64u)
    {
        const __m512i oc = _mm512_load_si512((const void*)(b->ocls + p));
        const uint64_t own = (uint64_t)_mm512_test_epi8_mask(oc, oc);
        _mm512_store_si512((void*)(base + p), _mm512_maskz_set1_epi16((__mmask32)own, 1));
        _mm512_store_si512((void*)(base + p + 32u), _mm512_maskz_set1_epi16((__mmask32)(own >> 32), 1));
    }
    memset(base + n, 0, 64u * sizeof(uint16_t));
    const uint32_t nszt = b->nszt;
    for (uint32_t i = 0u; i < nszt; i += 1u)
    {
        const uint32_t p = b->szt[i];
        b->ocls[p] = WFB_C_SIZET;
        base[p] = (uint16_t)(base[p] + 1u);
    }
    const uint32_t ncal = b->ncal;
    for (uint32_t i = 0u; i < ncal; i += 1u)
    {
        const uint32_t o = b->cal[i];
        const uint32_t e = wfb_end_of(b, o);
        WfbCall* const cl = &b->call[i + 1u];
        cl->open = (uint16_t)o;
        cl->close = (uint16_t)e;
        cl->psep = (uint16_t)o;
        cl->nargs = 0u;
        b->cidx[e] = (uint16_t)(i + 1u);
        b->ocls[e] = WFB_C_CALL;
        base[e] = (uint16_t)(base[e] + 1u);
    }
    b->call[0].nargs = 0u;
    const uint32_t ncma = b->ncma;
    for (uint32_t i = 0u; i < ncma; i += 1u)
    {
        const uint32_t p = b->cma[i];
        const uint32_t e = wfb_end_of(b, p);
        const uint32_t ci = b->cidx[e];
        WfbCall* const cl = &b->call[ci];
        const uint32_t k = cl->nargs;
        const uint32_t is = (uint32_t)(ci != 0u);
        cl->end[k & (WFB_CALL_ARGS - 1u)] = (uint16_t)p;
        cl->nargs = (uint8_t)(k + 1u);
        b->lt[p] = cl->psep;
        cl->psep = (uint16_t)p;
        b->ocls[p] = (uint8_t)(is * WFB_C_ARG);
        base[p] = (uint16_t)(base[p] + is);
        // A comma operator inside parens is left to the scalar path.
        b->badw[p >> 6] |= (uint64_t)(is == 0u && b->depth[p] != 0u) << (p & 63u);
    }
    for (uint32_t i = 1u; i <= ncal; i += 1u)
    {
        // The last argument ends at the closer; `f()` has none.
        WfbCall* const cl = &b->call[i];
        const uint32_t k = cl->nargs;
        const uint32_t has = (uint32_t)(cl->close != cl->open + 1u);
        cl->end[k & (WFB_CALL_ARGS - 1u)] = cl->close;
        cl->nargs = (uint8_t)(k + has);
    }
    const uint32_t nixo = b->nixo;
    for (uint32_t i = 0u; i < nixo; i += 1u)
    {
        const uint32_t e = wfb_end_of(b, b->ixo[i]);
        b->ixe[i] = (uint16_t)e;
        b->iop[e] = b->ixo[i];
    }
}

WFB_INLINE uint32_t wfb_node(uint32_t p, uint32_t c, uint32_t dist)
{
    return p | (c << 16) | ((dist < 255u ? dist : 255u) << 24);
}

// Postfix ranks: histogram of reductions, prefix sum, reverse placement; then the mop slots of every node.
WFB_NOINLINE void wfb_ranks(WfbCtx* restrict b)
{
    const uint32_t n = b->n;
    uint16_t* const base = b->base;
    const uint32_t nrd = b->nrd;
    for (uint32_t i = 0u; i < nrd; i += 1u)
    {
        const uint32_t p = b->rd[i];
        const uint32_t e = wfb_end_of(b, p);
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
    memset(rec, 0, ((size_t)nn + 64u) * sizeof(uint32_t));
    // Reducers, last first. An infix operator's left operand is the last node produced up to its own token; a prefix
    // operator's only operand is the node before it.
    for (uint32_t i = nrd; i != 0u; i -= 1u)
    {
        const uint32_t p = b->rd[i - 1u];
        const uint32_t e = b->re[i - 1u];
        const uint32_t c = b->rcls[p];
        const uint32_t r = base[e];
        base[e] = (uint16_t)(r + 1u);
        const uint32_t dist = c >= WFB_FIRST_UNARY ? 1u : r + 1u - base[p + 1u];
        rec[r] = wfb_node(p, c, dist);
        b->re[i - 1u] = (uint16_t)r; // from here on: the reducer's rank
        b->fars += (uint32_t)(dist > 63u);
    }
    const uint32_t now = b->now;
    for (uint32_t i = 0u; i < now; i += 1u)
    {
        const uint32_t p = b->ow[i];
        rec[base[p]] = wfb_node(p, b->ocls[p], 1u);
    }
    const uint32_t nlf = b->nlf;
    for (uint32_t i = 0u; i < nlf; i += 1u)
    {
        const uint32_t p = b->lf[i];
        rec[base[p]] = wfb_node(p, b->ocls[p], 0u);
    }
    const uint32_t nct = b->nct;
    for (uint32_t i = 0u; i < nct; i += 1u)
    {
        const uint32_t p = b->ct[i];
        const uint32_t c = b->ocls[p];
        rec[base[p]] = wfb_node(p, c, (uint32_t)(c == WFB_C_COND));
    }
    const uint32_t nds = b->nds;
    for (uint32_t i = 0u; i < nds; i += 1u)
    {
        const uint32_t p = b->dst[i];
        rec[base[p]] = wfb_node(p, WFB_C_HS, 0u);
    }
    const uint32_t nszt = b->nszt;
    for (uint32_t i = 0u; i < nszt; i += 1u)
    {
        const uint32_t p = b->szt[i];
        rec[base[p]] = wfb_node(p, WFB_C_SIZET, 0u);
    }
    const uint32_t nixo = b->nixo;
    for (uint32_t i = 0u; i < nixo; i += 1u)
    {
        const uint32_t o = b->ixo[i];
        const uint32_t e = b->ixe[i];
        const uint32_t r = base[e];
        const uint32_t dist = r + 1u - base[o + 1u];
        rec[r] = wfb_node(e, WFB_C_INDEX, dist);
        b->fars += (uint32_t)(dist > 63u);
    }
    const uint32_t ncma = b->ncma;
    for (uint32_t i = 0u; i < ncma; i += 1u)
    {
        const uint32_t p = b->cma[i];
        if (b->ocls[p] != 0u)
        {
            const uint32_t r = base[p];
            const uint32_t dist = r + 1u - base[(uint32_t)b->lt[p] + 1u];
            rec[r] = wfb_node(p, WFB_C_ARG, dist);
            b->fars += (uint32_t)(dist > 63u);
        }
    }
    const uint32_t ncal = b->ncal;
    for (uint32_t i = 1u; i <= ncal; i += 1u)
    {
        const WfbCall* const cl = &b->call[i];
        const uint32_t r = base[cl->close];
        const uint32_t dist = r + 1u - base[(uint32_t)cl->psep + 1u];
        rec[r] = wfb_node(cl->close, WFB_C_CALL, dist);
        b->fars += (uint32_t)(dist > 63u);
    }
    // First slot of every node: a prefix sum of the classes' slot counts.
    __m512i sc = _mm512_setzero_si512();
    const __m512i tab = wfb_ld(wfb_nslot);
    for (uint32_t r = 0u; r < nn + 1u; r += 16u)
    {
        const __m512i v = _mm512_load_si512((const void*)(rec + r));
        const __m512i cls = _mm512_and_si512(_mm512_srli_epi32(v, 16), _mm512_set1_epi32(255));
        const __m512i c0 = _mm512_and_si512(_mm512_permutexvar_epi8(cls, tab), _mm512_set1_epi32(255));
        __m512i q = _mm512_add_epi32(c0, _mm512_alignr_epi32(c0, z, 15));
        q = _mm512_add_epi32(q, _mm512_alignr_epi32(q, z, 14));
        q = _mm512_add_epi32(q, _mm512_alignr_epi32(q, z, 12));
        q = _mm512_add_epi32(q, _mm512_alignr_epi32(q, z, 8));
        const __m512i in = _mm512_add_epi32(q, sc);
        _mm512_store_si512((void*)(b->sb + r), _mm512_sub_epi32(in, c0));
        sc = _mm512_permutexvar_epi32(_mm512_set1_epi32(15), in);
    }
    b->nslots = b->sb[nn];
}

// ---------------------------------------------------------------------------------------------------------------------
// Capturing: the scalar path's helpers append to the engine's mop ring; a capture takes what they append.

WFB_INLINE uint32_t wfb_cap_begin(const WfEngine* eng)
{
    return eng->mop_count;
}

// Moves the mops appended since mc0 into the arena; returns their count, *start their place.
WFB_NOINLINE uint32_t wfb_cap_end(WfEngine* eng, WfbCtx* b, uint32_t mc0, uint32_t* start)
{
    const uint32_t n = eng->mop_count - mc0;
    const uint32_t at = b->narena;
    memcpy(b->m + WFB_MAX_SLOT + at, eng->mops + mc0, (size_t)n * sizeof(uint64_t));
    b->narena = at + n;
    eng->mop_count = mc0;
    *start = at;
    return n;
}

WFB_INLINE uint64_t wfb_marker(uint32_t start, uint32_t n)
{
    return WFB_OVF | (uint64_t)n | ((uint64_t)start << 32);
}

// Puts the captured mops where node r's go: into its slots when they fit, else behind a marker.
static void wfb_place(WfEngine* eng, WfbCtx* b, uint32_t r, uint32_t mc0)
{
    const uint32_t n = eng->mop_count - mc0;
    const uint32_t s = b->sb[r];
    const uint32_t cap = b->sb[r + 1u] - s;
    if (n <= cap)
    {
        for (uint32_t i = 0u; i < n; i += 1u)
        {
            b->m[s + i] = eng->mops[mc0 + i];
        }
        b->ccp[r] = s + n - 1u;
        eng->mop_count = mc0;
    }
    else
    {
        uint32_t start = 0u;
        (void)wfb_cap_end(eng, b, mc0, &start);
        b->m[s] = wfb_marker(start, n);
        b->ccp[r] = WFB_MAX_SLOT + start + n - 1u;
    }
}

enum WfbWhy
{
    WFB_OK = 0,
    WFB_WHY_TOKEN,
    WFB_WHY_PARAMS,
    WFB_WHY_DECL,
    WFB_WHY_DECL_INIT,
    WFB_WHY_CALLEE,
    WFB_WHY_CALL_FULL,
    WFB_WHY_CALL_ARGS,
    WFB_WHY_CALL_COUNT,
    WFB_WHY_INDEX_FORM,
    WFB_WHY_LEAF,
    WFB_WHY_CTL,
    WFB_WHY_DEEP,
    WFB_WHY_STATE,
    WFB_WHY_TYPE,
    WFB_WHY_SIZE,
    WFB_WHY_COUNT,
};

static const char* const wfb_why_names[WFB_WHY_COUNT] = {
    "ok", "token", "params", "decl", "decl-init", "callee", "call-full", "call-args", "call-count", "index-form", "leaf", "ctl", "deep", "state", "type", "size"};

WFB_INLINE void wfb_fail(WfbFn* f, uint32_t why)
{
    f->why = (uint8_t)(f->bad != 0u ? f->why : why);
    f->bad = 1u;
}

// ---------------------------------------------------------------------------------------------------------------------
// The walk: one pass per function over the events that change the engine's state, in token order. Expressions are not
// evaluated here; only what later passes cannot recompute is recorded: every leaf's binding, every call's plan with its
// frame slots, declared homes and string offsets.

typedef struct WfbScope
{
    uint32_t end;
    uint32_t mark;
} WfbScope;

typedef struct WfbWalk
{
    uint32_t cur;  // next token whose leaves are not bound yet
    uint32_t li;   // next leaf
    uint32_t ci;   // next call
    uint32_t xi;   // next index opener
    uint32_t ti;   // next sizeof(type)
    uint32_t ei;   // next sizeof expression
    WfbFn* f;
} WfbWalk;

// Where the value of node r lives when it is pushed under an index expression: 0 nowhere volatile (frame, callee-saved
// register, constant), 1 an lvalue on a volatile register, 2 a volatile value register, 3 not known here.
static uint32_t wfb_form(const WfbCtx* b, uint32_t r)
{
    uint32_t result = 3u;
    bool through_arrow = false;
    for (uint32_t guard = 0u; guard < 64u; guard += 1u)
    {
        const uint32_t rc = b->rec[r];
        const uint32_t c = (rc >> 16) & 255u;
        if (c == WFB_C_ID)
        {
            const uint64_t v = b->val[r];
            if ((v & BUSTER_WF_VAL_FAST_LOCAL) != 0u)
            {
                result = through_arrow && (v & BUSTER_WF_VAL_LVAL) != 0u ? 1u : 0u;
            }
            else
            {
                const uint32_t k = wf_bind_sym_kind(v);
                const bool data = k == WF_SYM_GLOBAL_DATA || k == WF_SYM_GLOBAL_RODATA || k == WF_SYM_GLOBAL_BSS;
                result = !data ? 3u : (through_arrow || (wf_val_type(v) & BUSTER_WF_TY_ARRAY) == 0u ? 1u : 2u);
            }
            break;
        }
        else if (c == WFB_C_MEMB)
        {
            const bool arrow = b->kind[(rc & 0xffffu) - 1u] == WF_TOK_ARROW;
            const uint32_t cc = (b->rec[r - 1u] >> 16) & 255u;
            if (arrow && cc != WFB_C_ID)
            {
                // The operand of this arrow is itself an lvalue: its pointer is loaded into a volatile register.
                result = cc == WFB_C_MEMB || cc == WFB_C_INDEX || cc == WFB_C_DEREF ? 1u : 3u;
                break;
            }
            through_arrow = through_arrow || arrow;
            r -= 1u;
        }
        else
        {
            result = c == WFB_C_INDEX || c == WFB_C_DEREF ? 1u : 3u;
            break;
        }
    }
    return result;
}

typedef struct WfbAlloc
{
    uint32_t pos;
    uint32_t what; // call number << 4 | argument, or index opener list position | 1 << 31
} WfbAlloc;

#define WFB_MAX_ALLOC 1024u

// Nearly sorted already.
static void wfb_sort_events(WfbAlloc* v, uint32_t n)
{
    for (uint32_t i = 1u; i < n; i += 1u)
    {
        const WfbAlloc x = v[i];
        uint32_t j = i;
        for (; j > 0u && v[j - 1u].pos > x.pos; j -= 1u)
        {
            v[j] = v[j - 1u];
        }
        v[j] = x;
    }
}

static bool wfb_is_leaf_arg(const WfbCtx* b, uint32_t s, uint32_t e)
{
    bool leaf = false;
    if (e == s + 1u)
    {
        const uint32_t k = b->kind[s];
        if (k == WF_TOK_IDENT)
        {
            const uint64_t v = b->val[b->base[s]];
            const uint32_t aty = wf_val_type(v);
            const uint32_t rm = (aty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
            leaf = wf_bind_is_fast(v) && (aty & rm) == 0u;
        }
        else
        {
            leaf = k == WF_TOK_INT || k == WF_TOK_STR || k == WF_TOK_CHAR;
        }
    }
    return leaf;
}

// sizeof in [w->cur, end): the scalar path's constant, and no code for the operand.
static void wfb_sizeofs(WfEngine* eng, WfbCtx* b, WfbWalk* w, uint32_t end)
{
    WfbFn* const f = w->f;
    for (; w->ti < b->nszt && b->szt[w->ti] < end; w->ti += 1u)
    {
        const uint32_t p = b->szt[w->ti];
        uint32_t q = p;
        while (q > f->s && b->kind[q] != WF_TOK_KW_SIZEOF)
        {
            q -= 1u;
        }
        const uint32_t mc0 = wfb_cap_begin(eng);
        eng->expr_io[0] = (uint64_t)(b->t0 + q);
        eng->expr_io[2] = 0u;
        eng->expr_io[3] = 0u;
        const WfVal v = wf_expr_rare_atom_warm(eng);
        if (eng->mop_count != mc0 || (uint32_t)eng->expr_io[0] != b->t0 + p + 1u)
        {
            wfb_fail(f, WFB_WHY_LEAF);
        }
        eng->mop_count = mc0;
        b->val[b->base[p]] = v;
    }
    for (; w->ei < b->nsze && b->sze[w->ei] < end; w->ei += 1u)
    {
        const uint32_t p = b->sze[w->ei];
        const uint32_t r0 = b->base[p + 1u];
        uint32_t r = r0;
        while (r < f->r1 && (b->rec[r] & 0xffffu) != p)
        {
            r += 1u;
        }
        const uint32_t mc0 = wfb_cap_begin(eng);
        eng->expr_io[0] = (uint64_t)(b->t0 + p);
        eng->expr_io[2] = 0u;
        eng->expr_io[3] = 0u;
        const WfVal v = wf_expr_rare_atom_warm(eng);
        if (eng->mop_count != mc0 || r == f->r1)
        {
            wfb_fail(f, WFB_WHY_LEAF);
        }
        eng->mop_count = mc0;
        memset(&b->rec[r0], 0, (size_t)(r - r0) * sizeof(uint32_t));
        b->rec[r] = wfb_node(p, WFB_C_SIZET, 0u);
        b->val[r] = v;
    }
}

// Binds the leaves and plans the calls and indexes of [w->cur, end) under the current scope.
static void wfb_segment(WfEngine* eng, WfbCtx* b, WfbWalk* w, uint32_t end)
{
    WfbFn* const f = w->f;
    const WfBind* const binds = eng->binds;
    const uint32_t* const data = b->data;
    uint32_t li = w->li;
    const uint32_t le = f->lf[1];
    uint32_t ngl = b->ngl;
    WfbAlloc st[WFB_MAX_ALLOC];
    uint32_t nst = 0u;
    WfbAlloc sy[WFB_MAX_ALLOC];
    uint32_t nsy = 0u;
    for (; li < le && b->lf[li] < end; li += 1u)
    {
        const uint32_t p = b->lf[li];
        const uint32_t r = b->base[p];
        const uint32_t k = b->kind[p];
        if (BUSTER_LIKELY(k == WF_TOK_IDENT))
        {
            const uint64_t v = binds[data[p]];
            b->val[r] = v;
            // A direct call's callee is read by the call itself.
            const bool callee = b->kind[p + 1u] == WF_TOK_LPAREN;
            b->gl[ngl] = (uint16_t)r;
            ngl += (uint32_t)(!wf_bind_is_fast(v) && !callee);
            if (BUSTER_UNLIKELY(!callee && wf_bind_sym_kind(v) == WF_SYM_FUNC && (v & BUSTER_WF_VAL_FAST_LOCAL) == 0u && eng->ident_sym_idx[data[p]] == 0u && nsy < 64u))
            {
                sy[nsy++] = (WfbAlloc){ .pos = p, .what = data[p] };
            }
        }
        else if (k == WF_TOK_INT || k == WF_TOK_CHAR)
        {
            b->val[r] = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)data[p]);
        }
        else if (k == WF_TOK_STR)
        {
            // A string that is a whole argument is stored when its call is emitted, any other where it stands.
            const uint32_t pk = b->kind[p - 1u];
            const uint32_t no = b->ocls[p + 1u];
            const bool arg = (pk == WF_TOK_LPAREN || pk == WF_TOK_COMMA) && (no == WFB_C_ARG || no == WFB_C_CALL);
            b->val[r] = BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM;
            if (!arg)
            {
                b->gl[ngl++] = (uint16_t)r;
                if (nst < WFB_MAX_ALLOC)
                {
                    st[nst++] = (WfbAlloc){ .pos = p * 16u, .what = p };
                }
            }
        }
        else
        {
            const uint32_t mc0 = wfb_cap_begin(eng);
            eng->expr_io[0] = (uint64_t)(b->t0 + p);
            eng->expr_io[2] = 0u;
            eng->expr_io[3] = 0u;
            b->val[r] = wf_expr_rare_atom_warm(eng);
            if (eng->mop_count != mc0)
            {
                wfb_fail(f, WFB_WHY_LEAF); // floating and 64-bit constants that need a register
            }
            eng->mop_count = mc0;
        }
    }
    b->ngl = ngl;
    w->li = li;

    wfb_sizeofs(eng, b, w, end);

    WfbAlloc al[WFB_MAX_ALLOC];
    uint32_t nal = 0u;
    uint32_t ci = w->ci;
    const uint32_t ce = f->cl[1];
    for (; ci < ce && b->cal[ci] < end; ci += 1u)
    {
        WfbCall* const cl = &b->call[ci + 1u];
        const uint32_t o = cl->open;
        if (b->rec[b->base[cl->close]] == 0u)
        {
            continue; // inside an unevaluated operand
        }
        const uint32_t id = data[o - 1u];
        const uint64_t bv = b->kind[o - 1u] == WF_TOK_IDENT && b->ocls[o - 1u] == WFB_C_ID ? binds[id] : 0u;
        cl->id = id;
        cl->bv = bv;
        cl->leaf = 0u;
        cl->nl = 0u;
        cl->first_nl = 0xffu;
        if (wf_bind_sym_kind(bv) != WF_SYM_FUNC || (bv & BUSTER_WF_VAL_FAST_LOCAL) != 0u)
        {
            wfb_fail(f, WFB_WHY_CALLEE);
            continue;
        }
        if ((bv & (UINT64_C(1) << 32)) != 0u)
        {
            wfb_fail(f, WFB_WHY_CALL_FULL);
            continue;
        }
        const uint32_t na = cl->nargs;
        if (na > 6u)
        {
            wfb_fail(f, WFB_WHY_CALL_ARGS);
            continue;
        }
        if (wf_bind_fn_has_plain_sig(bv) && na != wf_bind_fn_plain_nparams(bv))
        {
            wfb_fail(f, WFB_WHY_CALL_COUNT);
            continue;
        }
        uint32_t s = o + 1u;
        uint32_t leaf = 0u;
        uint32_t nl = 0u;
        uint32_t first = 0xffu;
        uint32_t second_start = 0u;
        uint32_t later[WFB_CALL_ARGS];
        uint32_t nlater = 0u;
        for (uint32_t a = 0u; a < na; a += 1u)
        {
            const uint32_t e = cl->end[a];
            const bool lone = wfb_is_leaf_arg(b, s, e);
            if (nl >= 2u && lone && b->kind[s] == WF_TOK_STR && nst < WFB_MAX_ALLOC)
            {
                st[nst++] = (WfbAlloc){ .pos = s * 16u, .what = s };
                b->gl[b->ngl++] = b->base[s];
            }
            if (lone && nl < 2u)
            {
                leaf |= 1u << a;
                if (b->kind[s] == WF_TOK_STR && nst < WFB_MAX_ALLOC)
                {
                    st[nst++] = (WfbAlloc){ .pos = (uint32_t)cl->close * 16u + 1u + a, .what = s };
                }
            }
            else
            {
                if (nl == 0u)
                {
                    first = a;
                }
                else
                {
                    second_start = nl == 1u ? s : second_start;
                    later[nlater++] = (e << 8) | a;
                }
                nl += 1u;
            }
            s = e + 1u;
        }
        cl->leaf = (uint8_t)leaf;
        cl->nl = (uint8_t)nl;
        cl->first_nl = (uint8_t)first;
        if (nl >= 2u && nal + na < WFB_MAX_ALLOC)
        {
            // The first gets its slot when the second is met, each later one after its own evaluation.
            al[nal++] = (WfbAlloc){ .pos = second_start * 2u, .what = ((ci + 1u) << 4) | first };
            for (uint32_t i = 0u; i < nlater; i += 1u)
            {
                al[nal++] = (WfbAlloc){ .pos = (later[i] >> 8) * 2u + 1u, .what = ((ci + 1u) << 4) | (later[i] & 255u) };
            }
        }
        if (eng->ident_sym_idx[id] == 0u && nsy < WFB_MAX_ALLOC)
        {
            sy[nsy++] = (WfbAlloc){ .pos = cl->close, .what = id };
        }
        if (nal + 8u >= WFB_MAX_ALLOC || nsy + 1u >= WFB_MAX_ALLOC || nst + 8u >= WFB_MAX_ALLOC)
        {
            wfb_fail(f, WFB_WHY_SIZE);
        }
    }
    w->ci = ci;

    uint32_t xi = w->xi;
    const uint32_t xe = f->ix[1];
    for (; xi < xe && b->ixo[xi] < end; xi += 1u)
    {
        const uint32_t o = b->ixo[xi];
        const uint32_t e = b->ixe[xi];
        bool simple = false;
        if (e == o + 2u)
        {
            const uint32_t k1 = b->kind[o + 1u];
            if (k1 == WF_TOK_INT || k1 == WF_TOK_CHAR)
            {
                simple = true;
            }
            else if (k1 == WF_TOK_IDENT)
            {
                const uint64_t ib = b->val[b->base[o + 1u]];
                const uint32_t ity = wf_val_type(ib);
                simple = wf_bind_is_fast(ib) && (ity & ~7u) == 0u && (wf_val_is_imm(ib) || (ity & 3u) >= 2u);
            }
        }
        b->lt[e] = (uint16_t)(simple ? 1u : 0u);
        if (!simple)
        {
            const uint32_t form = wfb_form(b, (uint32_t)b->base[o + 1u] - 1u);
            if (form == 1u && nal < WFB_MAX_ALLOC)
            {
                al[nal++] = (WfbAlloc){ .pos = o * 2u + 1u, .what = xi | UINT32_C(0x80000000) };
            }
            else if (form == 2u)
            {
                b->lt[e] = 3u;
            }
            else if (form != 0u)
            {
                wfb_fail(f, WFB_WHY_INDEX_FORM);
            }
        }
    }
    w->xi = xi;

    // A function that fails here leaves its symbols to the scalar path, which adds them in its own order.
    nal = f->bad != 0u ? 0u : nal;
    nsy = f->bad != 0u ? 0u : nsy;
    nst = f->bad != 0u ? 0u : nst;

    // Frame slots in the order the scalar path takes them.
    wfb_sort_events(al, nal);
    for (uint32_t i = 0u; i < nal; i += 1u)
    {
        eng->fn_next_slot -= 8;
        const uint32_t what = al[i].what;
        if ((what & UINT32_C(0x80000000)) != 0u)
        {
            // The spill of an index base: kept beside the closer, whose node reads it.
            const uint32_t e = b->ixe[what & 0x7fffffffu];
            b->ccp[b->base[e]] = (uint32_t)eng->fn_next_slot;
            b->lt[e] = 2u;
        }
        else
        {
            b->call[what >> 4].slot[what & 15u] = eng->fn_next_slot;
        }
    }
    wfb_sort_events(sy, nsy);
    for (uint32_t i = 0u; i < nsy; i += 1u)
    {
        if (eng->ident_sym_idx[sy[i].what] == 0u)
        {
            (void)wf_intern_undef_sym_cold(eng, sy[i].what);
        }
    }
    wfb_sort_events(st, nst);
    for (uint32_t i = 0u; i < nst; i += 1u)
    {
        const uint32_t p = st[i].what;
        const uint32_t r = b->base[p];
        if (b->rec[r] == 0u)
        {
            continue;
        }
        const uint32_t mc0 = wfb_cap_begin(eng);
        eng->expr_io[0] = (uint64_t)(b->t0 + p);
        eng->expr_io[2] = 0u;
        eng->expr_io[3] = 0u;
        const WfVal v = wf_expr_rare_atom_warm(eng);
        const uint64_t mop = eng->mops[mc0];
        const uint32_t want = WF_MOP_LEA_RIP | (3u << 6) | ((uint32_t)WF_REG_R8 << 8) | (1u << 16) | (BUSTER_WF_MOP_FLAG_RELOC << 20);
        if (eng->mop_count != mc0 + 1u || (uint32_t)mop != want || wf_val_type(v) != wf_ty_ptr(wf_ty_scalar(0u, false), 0u))
        {
            wfb_fail(f, WFB_WHY_LEAF); // wide strings
        }
        eng->mop_count = mc0;
        b->val[r] = BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM | (mop & UINT64_C(0xffffffff00000000));
    }
    w->cur = end;
}

// One past the statement that starts at token p.
static uint32_t wfb_stmt_end(const WfbCtx* b, uint32_t p, uint32_t limit)
{
    uint32_t result = limit;
    const uint8_t* const kind = b->kind;
    uint32_t pending_else = 0u;
    bool done = false;
    while (!done && p < limit)
    {
        const uint32_t k = kind[p];
        if (k == WF_TOK_LBRACE)
        {
            const uint32_t d = b->bdep[p];
            p += 1u;
            while (p < limit && !(kind[p] == WF_TOK_RBRACE && b->bdep[p] < d))
            {
                p += 1u;
            }
            p += 1u;
        }
        else if (k == WF_TOK_KW_IF || k == WF_TOK_KW_WHILE || k == WF_TOK_KW_FOR)
        {
            pending_else += (uint32_t)(k == WF_TOK_KW_IF);
            p += 1u;
            const uint32_t d = b->pdep[p];
            p += 1u;
            while (p < limit && b->pdep[p] >= d)
            {
                p += 1u;
            }
            p += 1u;
            continue;
        }
        else if (k == WF_TOK_KW_DO)
        {
            p = wfb_stmt_end(b, p + 1u, limit);
            while (p < limit && !(kind[p] == WF_TOK_SEMI && b->pdep[p] == 0u))
            {
                p += 1u;
            }
            p += 1u;
        }
        else if (k == WF_TOK_IDENT && kind[p + 1u] == WF_TOK_COLON)
        {
            p += 2u;
            continue;
        }
        else
        {
            while (p < limit && !(kind[p] == WF_TOK_SEMI && b->pdep[p] == 0u))
            {
                p += 1u;
            }
            p += 1u;
        }
        // A complete statement: an else continues the innermost open if.
        if (pending_else != 0u && p < limit && kind[p] == WF_TOK_KW_ELSE)
        {
            p += 1u;
            pending_else -= 1u;
        }
        else
        {
            done = true;
        }
    }
    result = p < limit ? p : limit;
    return result;
}

static void wfb_pop_scope(WfEngine* eng, WfbWalk* w, uint32_t mark, uint32_t at)
{
    if (mark < eng->undo_count)
    {
        // Registers are reused only while no label or goto has been met.
        if (w->f->goto_pos < at)
        {
            eng->fn_pad0 |= 2u;
        }
        wf_bind_pop_to(eng, mark);
    }
}

// The declaration at token q: homes and bindings as wf_stmt_local_decl_impl_warm gives them; initializers stay with the
// kernels, except where the scalar path takes the whole statement. Returns the token after it.
static uint32_t wfb_decl(WfEngine* eng, WfbCtx* b, WfbWalk* w, uint32_t q)
{
    WfbFn* const f = w->f;
    const uint8_t* const kinds = b->kind;
    const uint32_t* const datas = b->data;
    const uint32_t t0 = b->t0;
    const uint32_t start = q;
    const bool for_init = kinds[q - 1u] == WF_TOK_LPAREN;
    uint32_t base_ty = 0u;
    uint32_t base_ex = 0u;
    bool scalar_path = false;
    if (kinds[q] == WF_TOK_KW_INT && kinds[q + 1u] != WF_TOK_KW_CONST && kinds[q + 1u] != WF_TOK_KW_VOLATILE)
    {
        base_ty = 2u;
        q += 1u;
    }
    else
    {
        // The statement loop sends the other specifiers straight to the cold path.
        const bool fast = kinds[q] == WF_TOK_IDENT || (wf_role_lut[kinds[q]] & BUSTER_WF_ROLE_DECL_KW) != 0u;
        const uint64_t tr = fast ? wf_parse_fast_type_warm(eng, t0 + q, eng->fn_body_end) : UINT64_MAX;
        if (tr == UINT64_MAX)
        {
            scalar_path = true;
        }
        else
        {
            q = (uint32_t)(tr >> 32) - t0;
            base_ex = (uint32_t)(tr >> 24) & 255u;
            base_ty = (uint32_t)tr & BUSTER_WF_TY_MASK;
        }
    }
    uint32_t result = f->e;
    uint32_t part = start; // the declarator being read, or the whole statement for the first
    while (!scalar_path)
    {
        uint32_t ty = base_ty;
        bool lc = (base_ex & 8u) != 0u;
        bool lv = (base_ex & 16u) != 0u;
        bool lpc = (base_ex & 1u) != 0u;
        while (kinds[q] == WF_TOK_STAR || (wf_role_lut[kinds[q]] & BUSTER_WF_ROLE_QUAL) != 0u)
        {
            const uint8_t pk = kinds[q];
            if (pk == WF_TOK_STAR)
            {
                lpc = lc;
                lc = false;
                lv = false;
                ty = wf_ty_ptr_warm(ty);
            }
            else
            {
                lc = lc || pk == WF_TOK_KW_CONST;
                lv = lv || pk == WF_TOK_KW_VOLATILE;
            }
            q += 1u;
        }
        const uint8_t after = kinds[q + 1u];
        const bool is_st = (ty & BUSTER_WF_TY_STRUCT) != 0u && (ty & BUSTER_WF_TY_PTR_MASK) == 0u;
        const bool is_void0 = (ty & BUSTER_WF_TY_VOID) != 0u && (ty & BUSTER_WF_TY_PTR_MASK) == 0u;
        if (kinds[q] != WF_TOK_IDENT || is_void0 || (wf_role_lut[after] & BUSTER_WF_ROLE_DECL_AFTER) == 0u)
        {
            scalar_path = true;
            break;
        }
        const uint32_t vid = datas[q];
        const uint8_t dex = (uint8_t)((base_ex & 6u) | (lpc ? 1u : 0u) | (lc ? 8u : 0u) | (lv ? 16u : 0u));
        if (BUSTER_UNLIKELY((dex | (eng->ident_ty_extra[vid] & BUSTER_WF_IDENT_TY_MASK)) != 0u))
        {
            wf_set_ty_extra(eng, vid, dex);
        }
        if (BUSTER_UNLIKELY(wf_bind_sym_kind(eng->binds[vid]) == WF_SYM_TYPEDEF))
        {
            wfb_fail(f, WFB_WHY_DECL); // a local that hides a type name changes how later tokens parse
        }
        if (BUSTER_UNLIKELY(is_st))
        {
            if (after == WF_TOK_ASSIGN)
            {
                wfb_fail(f, WFB_WHY_DECL_INIT);
            }
            uint32_t st_bsz = 0u;
            int32_t slot_off = 0;
            wf_bind_push(eng, vid, wf_stmt_local_struct_alloc_cold(eng, ty, &st_bsz, &slot_off));
        }
        else
        {
            const uint32_t nc = eng->fn_next_callee;
            const uint32_t ur = (uint32_t)(!lv) & (uint32_t)(nc < eng->fn_used_callee) &
                                ((uint32_t)(nc < 4u) | (uint32_t)((ty & BUSTER_WF_TY_PTR_MASK) == 0u)) & (uint32_t)(!wf_ty_is_atomic(ty)) &
                                (uint32_t)(!wf_is_addr_taken_fast(eng, vid));
            const uint8_t creg = wf_callee_regs[nc & 7u];
            const uint32_t nnc = nc + ur;
            const int32_t nslot = eng->fn_next_slot - (int32_t)((1u - ur) << 3);
            eng->fn_next_slot = nslot;
            wf_bind_push(eng, vid, ur != 0u ? wf_bind_local_reg(creg, ty) : wf_bind_local_stack(nslot, ty));
            eng->fn_next_callee = (uint8_t)nnc;
            eng->fn_peak_callee = (uint8_t)(nnc > eng->fn_peak_callee ? nnc : eng->fn_peak_callee);
        }
        uint32_t next = q + 1u;
        if (after == WF_TOK_ASSIGN)
        {
            next = wfb_end_of(b, q + 1u);
            wfb_segment(eng, b, w, next);
            b->lt[q + 1u] = (uint16_t)(for_init ? 1u : 0u);
        }
        q = next + 1u;
        if (kinds[next] != WF_TOK_COMMA)
        {
            result = q;
            break;
        }
        part = q;
    }
    if (scalar_path)
    {
        // Arrays, function pointers and the like: the rest of the statement goes to the scalar path when none of it is a
        // live expression.
        uint32_t e = part;
        while (e < f->e && !(kinds[e] == WF_TOK_SEMI && b->pdep[e] == b->pdep[start]))
        {
            e += 1u;
        }
        const uint32_t r0 = b->base[start];
        const bool first = part == start;
        const uint32_t rp = (uint32_t)b->base[part] + (uint32_t)first;
        if (rp != b->base[e] || for_init)
        {
            wfb_fail(f, for_init ? WFB_WHY_DECL : WFB_WHY_DECL_INIT);
        }
        else
        {
            const uint32_t mc0 = wfb_cap_begin(eng);
            const uint32_t gen = eng->flush_gen;
            uint32_t np;
            if (first)
            {
                np = wf_lower_local_decl_cold(eng, t0 + start);
            }
            else
            {
                eng->decl_req_align = 0u;
                eng->spec_td_align = 0u;
                np = wf_lower_local_decl_loop_cold(eng, t0 + part, (uint8_t)b->bdep[start], base_ty, (uint8_t)base_ex, false, false, false);
            }
            if (np != t0 + e + 1u || eng->flush_gen != gen || (eng->mop_count != mc0 && rp != r0 + 1u))
            {
                wfb_fail(f, WFB_WHY_DECL);
            }
            wfb_place(eng, b, r0, mc0);
        }
        w->cur = e;
        result = e + 1u;
    }
    return result;
}

// Mirrors wf_lower_function's head, then walks the body. The function's binds are undone at the end.
static void wfb_walk(WfEngine* eng, WfbCtx* b, WfbFn* f, const WfFnJob* job)
{
    const WfTile* const tile = eng->tile;
    const uint32_t t0 = b->t0;
    const uint32_t body_start = t0 + f->s;
    const uint32_t body_end = t0 + f->e;
    const bool special = (job->fn_flags & 2u) != 0u;
    const uint32_t nparams = job->fn_flags >> 2;
    const uint32_t body_len = body_end - body_start;
    f->rodata0 = eng->rodata_used;
    f->start_lbl = eng->label_count++;
    eng->tok_kind = tile->kind;
    eng->tok_data = tile->data;
    eng->undo_count = 0u;
    eng->local_scope_depth = (uint16_t)(eng->local_scope_depth + 1u);
    eng->cur_fn_name_id = job->name_id;
    eng->cur_fn_name_sym = 0u;
    if (eng->fn_pad0 != 0u)
    {
        eng->goto_label_count = 0u;
        eng->switch_case_count = 0u;
        eng->switch_depth = 0u;
        eng->fn_pad0 = 0u;
    }
    eng->fn_at_bloom = 0u;
    eng->fn_nat = 0u;
    wf_scan_addr_taken_check_warm(eng, tile, body_start, body_end);
    uint32_t used_callee = body_len > 32u ? BUSTER_WF_MAX_CALLEE : 4u;
    if (body_len <= 16u && !special)
    {
        used_callee = nparams < 4u ? nparams : 4u;
    }
    const uint32_t mc0 = wfb_cap_begin(eng);
    uint32_t mc = mc0;
    int32_t next_slot = -(int32_t)(used_callee * 8u);
    if (BUSTER_LIKELY(nparams <= 6u && !special))
    {
        eng->fn_n_stack_params = 0u;
        const uint32_t* const param_ids = eng->cur_param_ids;
        const uint32_t* const param_types = eng->cur_param_types;
        WfBind* const binds = eng->binds;
        WfUndo* const undo = eng->undo;
        uint32_t next_callee = 0u;
        uint32_t uc = 0u;
        for (uint32_t a = 0u; a < nparams; a += 1u)
        {
            const uint32_t pid = param_ids[a];
            if (pid == 0u)
            {
                continue;
            }
            const uint32_t pty = param_types[a];
            const uint8_t in_r = wf_arg_regs[a];
            undo[uc].ident_id = pid;
            undo[uc].prev_next_callee = (uint8_t)next_callee;
            undo[uc].prev = binds[pid];
            uc += 1u;
            if (wf_bind_sym_kind(binds[pid]) == WF_SYM_TYPEDEF)
            {
                wfb_fail(f, WFB_WHY_PARAMS);
            }
            if (next_callee < used_callee && (next_callee < 4u || (pty & BUSTER_WF_TY_PTR_MASK) == 0u) && !wf_ty_is_atomic(pty) &&
                !wf_is_addr_taken_fast(eng, pid))
            {
                const uint8_t preg = wf_callee_regs[next_callee++];
                uint32_t mop = WF_MOP_MOV_RR | (3u << 6);
                if ((pty & (BUSTER_WF_TY_PTR_MASK | BUSTER_WF_TY_STRUCT)) == 0u && (pty & 3u) < 2u)
                {
                    const bool puns = (pty & BUSTER_WF_TY_UNSIGNED) != 0u || wf_ty_is_bool(pty);
                    mop = ((pty & 3u) == 0u ? (puns ? WF_MOP_MOVZX8_RR : WF_MOP_MOVSX8_RR) : (puns ? WF_MOP_MOVZX16_RR : WF_MOP_MOVSX16_RR)) | (2u << 6);
                }
                wf_store_mop32(eng, mc++, mop | ((uint32_t)preg << 8) | ((uint32_t)in_r << 12), 0u);
                binds[pid] = wf_bind_local_reg(preg, pty);
            }
            else
            {
                next_slot -= 8;
                wf_store_mop32(eng, mc++, WF_MOP_STORE_DISP | (3u << 6) | ((uint32_t)in_r << 8) | ((uint32_t)WF_REG_RBP << 12), (uint32_t)next_slot);
                binds[pid] = wf_bind_local_stack(next_slot, pty);
            }
        }
        eng->undo_count = uc;
        eng->fn_next_callee = (uint8_t)next_callee;
        eng->fn_next_slot = next_slot;
        eng->fn_sret_size = 0u;
    }
    else
    {
        mc = (uint32_t)wf_bind_params_slow_cold(eng, mc, nparams, used_callee, next_slot, job->ret_ty);
        if (eng->fn_sret_size != 0u || eng->fn_is_variadic)
        {
            wfb_fail(f, WFB_WHY_PARAMS);
        }
    }
    eng->mop_count = mc;
    f->pmn = wfb_cap_end(eng, b, mc0, &f->pm0);
    f->epi_lbl = eng->label_count++;
    eng->fn_body_end = body_end;
    eng->expr_end = body_end;
    eng->fn_ret_type = job->ret_ty;
    eng->fn_epilogue_label = f->epi_lbl;
    eng->fn_is_main = job->name_id == eng->main_ident_id;
    eng->fn_used_callee = (uint8_t)used_callee;
    eng->fn_peak_callee = eng->fn_next_callee;
    f->used_callee = used_callee;
    f->next_slot0 = eng->fn_next_slot;

    WfbWalk w = { .cur = f->s + 1u, .li = f->lf[0], .ci = f->cl[0], .xi = f->ix[0], .ti = f->st[0], .ei = f->se[0], .f = f };
    WfbScope sc[64];
    uint32_t nsc = 0u;
    for (uint32_t di = f->ds[0]; di < f->ds[1] && f->bad == 0u; di += 1u)
    {
        const uint32_t q = b->dst[di];
        while (nsc != 0u && sc[nsc - 1u].end <= q)
        {
            nsc -= 1u;
            wfb_segment(eng, b, &w, sc[nsc].end);
            wfb_pop_scope(eng, &w, sc[nsc].mark, sc[nsc].end);
        }
        wfb_segment(eng, b, &w, q);
        const uint32_t d = b->bdep[q];
        const uint32_t mark = eng->undo_count;
        uint32_t end = f->e;
        const bool for_init = b->kind[q - 1u] == WF_TOK_LPAREN;
        if (for_init)
        {
            uint32_t h = q;
            while (h < f->e && b->pdep[h] != 0u)
            {
                h += 1u;
            }
            end = wfb_stmt_end(b, h + 1u, f->e);
        }
        else if (d > b->bdep[f->s])
        {
            end = q;
            while (end < f->e && b->bdep[end] >= d)
            {
                end += 1u;
            }
        }
        if ((for_init || d > b->bdep[f->s]) && !(nsc != 0u && sc[nsc - 1u].end == end))
        {
            if (nsc < 64u)
            {
                sc[nsc++] = (WfbScope){ .end = end, .mark = mark };
            }
            else
            {
                wfb_fail(f, WFB_WHY_DECL);
            }
        }
        w.cur = q;
        w.cur = wfb_decl(eng, b, &w, q);
    }
    while (nsc != 0u && f->bad == 0u)
    {
        nsc -= 1u;
        wfb_segment(eng, b, &w, sc[nsc].end);
        wfb_pop_scope(eng, &w, sc[nsc].mark, sc[nsc].end);
    }
    if (f->bad == 0u)
    {
        wfb_segment(eng, b, &w, f->e);
    }
    f->next_slot = eng->fn_next_slot;
    f->peak_callee = eng->fn_peak_callee;
    f->rodata1 = eng->rodata_used;
    f->used_callee = eng->fn_used_callee;
    eng->fn_pad0 = 0u;
    if (eng->tag_undo_count != 0u)
    {
        wf_tag_pop_to(eng, 0u);
    }
    wf_bind_pop_to(eng, 0u);
    eng->local_scope_depth = (uint16_t)(eng->local_scope_depth - 1u);
    eng->cur_fn_name_id = 0u;
}

// ---------------------------------------------------------------------------------------------------------------------
// Control flow: labels and jumps from the structure alone. Conditions, returns and short-circuit operators get their
// labels as inputs; the kernels write their branches.

typedef struct WfbFrame
{
    uint32_t head;
    uint32_t cont;
    uint32_t end;
    uint32_t step0; // rank range of a for step
    uint32_t step1;
    uint8_t kind; // as WfCtrlFrame: 1 if, 2 else, 3 while, 4 for, 6 do
    uint8_t bd;   // brace depth of the body, 255 for a single statement
} WfbFrame;

#define WFB_LABEL_MOP(l) (WF_MOP_LABEL | (BUSTER_WF_MOP_FLAG_LABEL << 20) | ((uint64_t)(l) << 32))
#define WFB_JMP_MOP(l) (WF_MOP_JMP_REL32 | (2u << 6) | (BUSTER_WF_MOP_FLAG_BRANCH << 20) | ((uint64_t)(l) << 32))

static void wfb_control(WfEngine* eng, WfbCtx* b, WfbFn* f)
{
    const uint8_t* const kind = b->kind;
    WfbFrame fr[128];
    uint32_t sp = 0u;
    struct
    {
        uint32_t id;
        uint32_t lbl;
        uint32_t placed;
    } gt[64];
    uint32_t ngt = 0u;
    uint32_t co = f->co[0];
    WfbFrame loop = {0};    // the while or for whose header is being read
    WfbFrame tail = {0};    // the do whose `while (...)` is being read
    bool in_tail = false;
    uint32_t semis = 0u;
    for (uint32_t i = f->ct[0]; i < f->ct[1] && f->bad == 0u; i += 1u)
    {
        const uint32_t p = b->ct[i];
        const uint32_t k = kind[p];
        const uint32_t r = b->base[p];
        uint64_t out[64];
        uint32_t n = 0u;
        bool close = false;
        uint32_t closed_d = 255u;
        if (k == WF_TOK_RPAREN)
        {
            const uint32_t kw = kind[b->cto[co] - 1u];
            co += 1u;
            const uint8_t bd = kind[p + 1u] == WF_TOK_LBRACE ? b->bdep[p + 1u] : 255u;
            if (in_tail)
            {
                b->val[r] = tail.end;
            }
            else if (kw == WF_TOK_KW_IF)
            {
                const uint32_t l = eng->label_count++;
                b->val[r] = l;
                fr[sp++] = (WfbFrame){ .end = l, .kind = 1u, .bd = bd };
            }
            else if (kw == WF_TOK_KW_WHILE)
            {
                loop.end = eng->label_count++;
                b->val[r] = loop.end;
                loop.kind = 3u;
                loop.bd = bd;
                fr[sp++] = loop;
            }
            else if (kw == WF_TOK_KW_FOR)
            {
                b->rec[r] = wfb_node(p, WFB_C_NONE, 0u);
                loop.step1 = r;
                loop.kind = 4u;
                loop.bd = bd;
                fr[sp++] = loop;
                semis = 0u;
            }
            else
            {
                wfb_fail(f, WFB_WHY_CTL);
            }
            if (sp >= 120u)
            {
                wfb_fail(f, WFB_WHY_SIZE);
            }
        }
        else if (k == WF_TOK_RBRACE)
        {
            close = true;
            closed_d = (uint32_t)b->bdep[p] + 1u;
        }
        else if (k == WF_TOK_SEMI)
        {
            if (b->pdep[p] != 0u)
            {
                if (semis == 0u)
                {
                    loop = (WfbFrame){ .head = eng->label_count, .cont = eng->label_count + 1u, .end = eng->label_count + 2u };
                    eng->label_count += 3u;
                    out[n++] = WFB_LABEL_MOP(loop.head);
                    semis = 1u;
                }
                else
                {
                    b->val[r] = loop.end;
                    loop.step0 = r + 1u;
                    semis = 2u;
                }
            }
            else
            {
                if (in_tail)
                {
                    out[n++] = WFB_JMP_MOP(tail.head);
                    out[n++] = WFB_LABEL_MOP(tail.end);
                    in_tail = false;
                }
                close = true;
            }
        }
        else if (k == WF_TOK_KW_WHILE)
        {
            if (in_tail)
            {
                out[n++] = WFB_LABEL_MOP(tail.cont);
            }
            else
            {
                loop = (WfbFrame){ .head = eng->label_count++ };
                out[n++] = WFB_LABEL_MOP(loop.head);
            }
        }
        else if (k == WF_TOK_KW_DO)
        {
            WfbFrame d = { .head = eng->label_count, .cont = eng->label_count + 1u, .end = eng->label_count + 2u, .kind = 6u };
            eng->label_count += 3u;
            d.bd = kind[p + 1u] == WF_TOK_LBRACE ? b->bdep[p + 1u] : 255u;
            out[n++] = WFB_LABEL_MOP(d.head);
            fr[sp++] = d;
        }
        else if (k == WF_TOK_KW_BREAK || k == WF_TOK_KW_CONTINUE)
        {
            uint32_t c = sp;
            while (c != 0u && !(fr[c - 1u].kind == 3u || fr[c - 1u].kind == 4u || fr[c - 1u].kind == 6u))
            {
                c -= 1u;
            }
            if (c == 0u)
            {
                wfb_fail(f, WFB_WHY_CTL);
            }
            else
            {
                const WfbFrame* const t = &fr[c - 1u];
                out[n++] = WFB_JMP_MOP(k == WF_TOK_KW_BREAK ? t->end : (t->kind == 3u ? t->head : t->cont));
            }
        }
        else if (k == WF_TOK_KW_GOTO || k == WF_TOK_COLON)
        {
            const uint32_t id = b->data[k == WF_TOK_COLON ? p - 1u : p + 1u];
            uint32_t g = 0u;
            while (g < ngt && gt[g].id != id)
            {
                g += 1u;
            }
            if (g == ngt)
            {
                if (ngt == 64u)
                {
                    wfb_fail(f, WFB_WHY_CTL);
                    break;
                }
                gt[ngt].id = id;
                gt[ngt].lbl = eng->label_count++;
                gt[ngt].placed = 0u;
                ngt += 1u;
            }
            if (k == WF_TOK_COLON)
            {
                if (gt[g].placed != 0u)
                {
                    wfb_fail(f, WFB_WHY_CTL);
                }
                gt[g].placed = 1u;
                out[n++] = WFB_LABEL_MOP(gt[g].lbl);
            }
            else
            {
                out[n++] = WFB_JMP_MOP(gt[g].lbl);
            }
        }
        else if (k == WF_TOK_KW_RETURN)
        {
            if ((eng->fn_ret_type & (BUSTER_WF_TY_VOID | BUSTER_WF_TY_PTR_MASK)) != BUSTER_WF_TY_VOID)
            {
                wfb_fail(f, WFB_WHY_CTL);
            }
            if (p + 2u < f->e || eng->fn_is_main)
            {
                out[n++] = WFB_JMP_MOP(f->epi_lbl);
            }
        }
        else
        {
            wfb_fail(f, WFB_WHY_CTL);
        }
        while (close && sp != 0u && fr[sp - 1u].bd >= closed_d && n < 56u)
        {
            const WfbFrame t = fr[--sp];
            const uint32_t np = p + 1u;
            if (t.kind == 1u && kind[np] == WF_TOK_KW_ELSE)
            {
                const uint32_t after = eng->label_count++;
                out[n++] = WFB_JMP_MOP(after);
                out[n++] = WFB_LABEL_MOP(t.end);
                fr[sp++] = (WfbFrame){ .end = after, .kind = 2u, .bd = kind[np + 1u] == WF_TOK_LBRACE ? b->bdep[np + 1u] : 255u };
                close = false;
            }
            else if (t.kind == 6u)
            {
                tail = t;
                in_tail = true;
                close = false;
            }
            else if (t.kind == 4u)
            {
                out[n++] = WFB_LABEL_MOP(t.cont);
                if (t.step0 < t.step1)
                {
                    if (b->nstep < 4096u)
                    {
                        // The step's mops are moved here once its kernels have run.
                        b->step[b->nstep] = (WfbStep){ .r0 = t.step0, .r1 = t.step1 };
                        out[n++] = WFB_OVF | WFB_OVF_STEP | (uint64_t)b->nstep;
                        b->nstep += 1u;
                    }
                    else
                    {
                        wfb_fail(f, WFB_WHY_SIZE);
                    }
                }
                out[n++] = WFB_JMP_MOP(t.head);
                out[n++] = WFB_LABEL_MOP(t.end);
            }
            else
            {
                if (t.kind == 3u)
                {
                    out[n++] = WFB_JMP_MOP(t.head);
                }
                out[n++] = WFB_LABEL_MOP(t.end);
            }
        }
        if (n >= 56u)
        {
            wfb_fail(f, WFB_WHY_SIZE);
        }
        else if (n != 0u)
        {
            const uint32_t s = b->sb[r];
            if (n <= 2u)
            {
                b->m[s] = out[0];
                b->m[s + 1u] = n == 2u ? out[1] : 0u;
            }
            else
            {
                memcpy(b->m + WFB_MAX_SLOT + b->narena, out, (size_t)n * sizeof(uint64_t));
                b->m[s] = wfb_marker(b->narena, n);
                b->narena += n;
            }
        }
    }
    for (uint32_t g = 0u; g < ngt; g += 1u)
    {
        if (gt[g].placed == 0u)
        {
            wfb_fail(f, WFB_WHY_CTL);
        }
    }
    if (sp != 0u || in_tail)
    {
        wfb_fail(f, WFB_WHY_CTL);
    }
}

// Inputs of returns, initializers and the short-circuit and conditional operators: labels, types, destinations.
static void wfb_links(WfEngine* eng, WfbCtx* b, WfbFn* f)
{
    for (uint32_t i = f->qu[0]; i < f->qu[1]; i += 1u)
    {
        const uint32_t q = b->quo[i];
        if (b->ocls[q] != WFB_C_QPUSH)
        {
            continue;
        }
        const uint32_t colon = wfb_end_of(b, q);
        const uint32_t rq = b->base[q];
        const uint32_t rc = b->base[colon];
        const uint64_t v = (uint64_t)eng->label_count | ((uint64_t)(eng->label_count + 1u) << 32);
        eng->label_count += 2u;
        b->val[rq] = v;
        b->val[rc] = v;
        if (b->rec[rc] != 0u)
        {
            b->rec[rc] = wfb_node(colon, WFB_C_CPUSH, rc - rq);
            b->fars += (uint32_t)(rc - rq > 63u);
        }
    }
    for (uint32_t i = f->rd[0]; i < f->rd[1]; i += 1u)
    {
        const uint32_t p = b->rd[i];
        const uint32_t c = b->rcls[p];
        const uint32_t r = b->re[i];
        if (c == WFB_C_RETURN)
        {
            const uint32_t e = wfb_end_of(b, p);
            const bool jump = e + 1u < f->e || eng->fn_is_main;
            b->val[r] = (uint64_t)eng->fn_ret_type | ((uint64_t)(jump ? f->epi_lbl + 1u : 0u) << 32);
        }
        else if (c == WFB_C_SCRED && b->rec[r] != 0u)
        {
            // Bits 0-31 label, 32 chained to the next node, 33 decides a condition, 34 `||`.
            const uint32_t up = b->rec[r + 1u];
            const uint32_t upc = (up >> 16) & 255u;
            const uint32_t up_tok = up & 0xffffu;
            const bool is_or = b->kind[p] == WF_TOK_LOR;
            const bool chained = upc == WFB_C_SCRED && b->kind[up_tok] == b->kind[p] && b->depth[up_tok] == b->depth[p];
            const bool cond = upc == WFB_C_COND;
            uint64_t v = (uint64_t)is_or << 34;
            if (chained)
            {
                v |= (b->val[r + 1u] & UINT64_C(0xffffffff)) | (UINT64_C(1) << 32);
            }
            else if (cond && !is_or)
            {
                v |= (uint64_t)(uint32_t)b->val[r + 1u] | (UINT64_C(1) << 33);
            }
            else
            {
                v |= (uint64_t)eng->label_count | ((uint64_t)cond << 33);
                eng->label_count += 1u;
            }
            b->val[r] = v;
            b->val[r - (b->rec[r] >> 24)] = v;
            if ((b->rec[r] >> 24) == 255u)
            {
                wfb_fail(f, WFB_WHY_SIZE);
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Attributes, top down: the value-stack slot a node's result goes to, whether it ends its evaluation, and where then.

enum WfbProp
{
    WFB_P_NONE = 0,
    WFB_P_SAME, // the parent's slot
    WFB_P_NEXT, // one slot up: the left operand is held below
    WFB_P_ALL,  // the parent's slot, root flag and destination
};

static const uint8_t wfb_prop[64] = {
    // low nibble: right operand (rank - 1); high nibble: left operand
    [WFB_C_MEMB] = WFB_P_SAME,
    [WFB_C_INDEX] = WFB_P_SAME << 4,
    [WFB_C_POST] = WFB_P_SAME,
    [WFB_C_SCPUSH] = WFB_P_SAME,
    [WFB_C_QPUSH] = WFB_P_SAME,
    [WFB_C_CPUSH] = WFB_P_NEXT | (WFB_P_SAME << 4),
    [WFB_C_ASG] = WFB_P_NEXT | (WFB_P_SAME << 4),
    [WFB_C_CASG] = WFB_P_NEXT | (WFB_P_SAME << 4),
    [WFB_C_ALU] = WFB_P_NEXT | (WFB_P_SAME << 4),
    [WFB_C_CMP] = WFB_P_NEXT | (WFB_P_SAME << 4),
    [WFB_C_SHIFT] = WFB_P_NEXT | (WFB_P_SAME << 4),
    [WFB_C_DIV] = WFB_P_NEXT | (WFB_P_SAME << 4),
    [WFB_C_SCRED] = WFB_P_NEXT | (WFB_P_SAME << 4),
    [WFB_C_TRED] = WFB_P_NEXT | (WFB_P_ALL << 4),
    [WFB_C_NEG] = WFB_P_SAME,
    [WFB_C_LNOT] = WFB_P_SAME,
    [WFB_C_DEREF] = WFB_P_SAME,
    [WFB_C_ADDR] = WFB_P_SAME,
    [WFB_C_PRE] = WFB_P_SAME,
    [WFB_C_CAST] = WFB_P_SAME,
};

#define WFB_AT_ROOT 8u

// One plus the value-stack slot whose register will hold node r's value (or its address), 0 when that is a constant, the
// frame or a callee-saved register. Types are not known yet, so a wrong answer is possible; the fix-ups check it.
static uint32_t wfb_live_slot(const WfbCtx* b, uint32_t r)
{
    const uint32_t mine = (b->at[r] & 7u) + 1u;
    uint32_t result = mine;
    bool done = false;
    for (uint32_t guard = 0u; guard < 64u && !done; guard += 1u)
    {
        const uint32_t rc = b->rec[r];
        const uint32_t c = (rc >> 16) & 255u;
        const uint32_t p = rc & 0xffffu;
        const uint32_t cr = r - 1u;
        const uint32_t cc = c >= WFB_FIRST_OP ? (b->rec[cr] >> 16) & 255u : 0u;
        const uint64_t cv = b->val[cr];
        const bool c_reg = cc == WFB_C_ID && (cv & (BUSTER_WF_VAL_FAST_LOCAL | BUSTER_WF_VAL_LVAL)) == BUSTER_WF_VAL_FAST_LOCAL;
        done = true;
        if (c == WFB_C_ID)
        {
            const uint64_t v = b->val[r];
            result = (v & BUSTER_WF_VAL_FAST_LOCAL) != 0u || wf_bind_sym_kind(v) == WF_SYM_ENUM_CONST ? 0u : mine;
        }
        else if (c == WFB_C_INT || c == WFB_C_SIZET || c == WFB_C_LIT)
        {
            result = c == WFB_C_LIT && b->kind[p] == WF_TOK_STR ? mine : 0u;
        }
        else if (c == WFB_C_MEMB)
        {
            const bool arrow = b->kind[p - 1u] == WF_TOK_ARROW;
            if (arrow && (cc == WFB_C_MEMB || cc == WFB_C_INDEX || cc == WFB_C_DEREF))
            {
                result = mine;
            }
            else if (arrow && cc == WFB_C_ID)
            {
                const bool arr = (cv & BUSTER_WF_VAL_FAST_LOCAL) != 0u && (wf_val_type(cv) & BUSTER_WF_TY_ARRAY) != 0u;
                result = c_reg || arr ? 0u : mine;
            }
            else
            {
                r = cr;
                done = false;
            }
        }
        else if (c == WFB_C_INDEX)
        {
            const uint32_t l = r - (rc >> 24);
            const uint64_t lv = b->val[l];
            const bool lid = ((b->rec[l] >> 16) & 255u) == WFB_C_ID && (lv & BUSTER_WF_VAL_FAST_LOCAL) != 0u;
            const bool still = lid && ((lv & BUSTER_WF_VAL_LVAL) == 0u || (wf_val_type(lv) & BUSTER_WF_TY_ARRAY) != 0u);
            result = cc == WFB_C_INT && still ? 0u : mine;
        }
        else if (c == WFB_C_CAST)
        {
            r = cr;
            done = false;
        }
        else if (c == WFB_C_ASG || c == WFB_C_CASG)
        {
            const uint64_t lv = b->val[r - (rc >> 24)];
            const bool lid = ((b->rec[r - (rc >> 24)] >> 16) & 255u) == WFB_C_ID;
            result = lid && (lv & (BUSTER_WF_VAL_FAST_LOCAL | BUSTER_WF_VAL_LVAL)) == BUSTER_WF_VAL_FAST_LOCAL ? 0u : mine;
        }
        else if (c == WFB_C_DEREF || c == WFB_C_PRE)
        {
            result = c_reg ? 0u : mine;
        }
        else if (c == WFB_C_NEG || c == WFB_C_LNOT)
        {
            result = cc == WFB_C_INT ? 0u : mine;
        }
        else if (c >= WFB_C_ALU && c <= WFB_C_DIV)
        {
            result = cc == WFB_C_INT && ((b->rec[r - (rc >> 24)] >> 16) & 255u) == WFB_C_INT ? 0u : mine;
        }
    }
    return result;
}

static void wfb_attrs(WfbCtx* b, WfbFn* f)
{
    uint8_t* const at = b->at;
    uint16_t* const pend = b->pend;
    memset(at + f->r0, WFB_AT_ROOT, f->r1 - f->r0);
    memset(b->cc + f->r0, 0, f->r1 - f->r0);
    memset(pend + f->r0, 0xff, (size_t)(f->r1 - f->r0) * sizeof(uint16_t));
    // The left parts of comma operators are not the last of their expression.
    // (Those inside parens go to the scalar path.)
    bool deep = false;
    for (uint32_t i = f->cm[0]; i < f->cm[1]; i += 1u)
    {
        const uint32_t p = b->cma[i];
        if (b->ocls[p] == 0u)
        {
            at[(uint32_t)b->base[p] - 1u] = 0u;
        }
    }
    // Initializers are evaluated into the variable's register, or rax.
    for (uint32_t i = f->rd[0]; i < f->rd[1]; i += 1u)
    {
        const uint32_t p = b->rd[i];
        if (b->rcls[p] == WFB_C_INIT)
        {
            const uint32_t r = b->re[i];
            const uint64_t v = b->val[r - (b->rec[r] >> 24)];
            const uint32_t dst = (v & BUSTER_WF_VAL_LVAL) == 0u ? (uint32_t)v & 15u : (uint32_t)WF_REG_RAX;
            at[r - 1u] = (uint8_t)(WFB_AT_ROOT | (dst << 4));
        }
    }
    // The first evaluated argument goes straight into its register.
    for (uint32_t i = f->cl[0]; i < f->cl[1]; i += 1u)
    {
        const WfbCall* const cl = &b->call[i + 1u];
        if (b->rec[b->base[cl->close]] != 0u && cl->nl != 0u)
        {
            const uint32_t a = cl->first_nl;
            const uint32_t e = cl->end[a];
            const uint32_t s = a == 0u ? (uint32_t)cl->open + 1u : (uint32_t)cl->end[a - 1u] + 1u;
            const uint32_t ra = (uint32_t)b->base[e] - 1u;
            const uint32_t areg = wf_arg_regs[a];
            at[ra] = (uint8_t)(WFB_AT_ROOT | (areg << 4));
            if (e == s + 3u && b->kind[s] == WF_TOK_IDENT && b->kind[s + 1u] == WF_TOK_ARROW)
            {
                b->cc[ra] = (uint8_t)(0x80u | areg); // `p->f` as the argument loads p through the argument's register
            }
        }
    }
    for (uint32_t r = f->r1; r > f->r0; r -= 1u)
    {
        const uint32_t n = r - 1u;
        const uint32_t rc = b->rec[n];
        const uint32_t c = (rc >> 16) & 255u;
        const uint32_t pr = wfb_prop[c];
        if (pr == 0u)
        {
            continue;
        }
        const uint32_t a = at[n];
        const uint32_t s = a & 7u;
        const uint32_t d = rc >> 24;
        const uint32_t q = pend[n];
        const uint32_t l = n - d;
        uint32_t up = s + 1u;
        if (c == WFB_C_SCRED && ((b->val[n] >> 32) & 1u) != 0u)
        {
            up = s;
        }
        deep = deep || up > 5u;
        const uint32_t rt = pr & 15u;
        const uint32_t lt = pr >> 4;
        if (lt != 0u)
        {
            if (d == 255u)
            {
                wfb_fail(f, WFB_WHY_SIZE);
                break;
            }
            at[l] = (uint8_t)(lt == WFB_P_ALL ? a : s);
            pend[l] = (uint16_t)q;
        }
        if (rt != 0u)
        {
            at[n - 1u] = (uint8_t)(rt == WFB_P_NEXT ? up : s);
            pend[n - 1u] = (uint16_t)(c >= WFB_C_ASG && c <= WFB_C_DIV ? l : q);
        }
        else if (c == WFB_C_INDEX && b->lt[rc & 0xffffu] != 1u)
        {
            // The index is evaluated on its own, above the registers that still hold operands.
            uint32_t x = b->lt[rc & 0xffffu] == 3u ? l : q;
            pend[n - 1u] = (uint16_t)x;
            uint32_t rb = 0u;
            while (x != WFB_NO_PEND)
            {
                const uint32_t y = wfb_live_slot(b, x);
                rb = y > rb ? y : rb;
                x = pend[x];
            }
            deep = deep || rb > 4u || (b->lt[rc & 0xffffu] == 3u && s > 2u);
            at[n - 1u] = (uint8_t)(WFB_AT_ROOT | (rb & 7u));
        }
    }
    if (deep)
    {
        wfb_fail(f, WFB_WHY_DEEP);
    }
}

// Heights over the ranks [ra, rb): 1 + max over operands, relaxed in registers 64 nodes at a time.
static void wfb_heights(WfbCtx* restrict b, uint32_t ra, uint32_t rb)
{
    const uint32_t* const rec = b->rec;
    uint8_t* const nh = b->nh;
    static const uint8_t pickb[64] __attribute__((aligned(64))) = {
        2, 6, 10, 14, 18, 22, 26, 30, 34, 38, 42, 46, 50, 54, 58, 62, 66, 70, 74, 78, 82, 86, 90, 94, 98, 102, 106, 110, 114, 118, 122, 126,
        3, 7, 11, 15, 19, 23, 27, 31, 35, 39, 43, 47, 51, 55, 59, 63, 67, 71, 75, 79, 83, 87, 91, 95, 99, 103, 107, 111, 115, 119, 123, 127};
    static const uint8_t hk[16] = {0, 0, 28, 56, 84, 112, 140, 168, 196, 224, 255, 255, 255, 255, 255, 255};
    const __m512i pick = wfb_ld(pickb);
    const __m512i iota = wfb_ld(wfb_iota);
    const __m512i one = _mm512_set1_epi8(1);
    const __m512i i64 = _mm512_add_epi8(iota, _mm512_set1_epi8(64));
    const __m512i ir = _mm512_add_epi8(iota, _mm512_set1_epi8(63));
    const __m512i first = _mm512_set1_epi8(WFB_FIRST_OP);
    const __m512i hkey = _mm512_broadcast_i32x4(_mm_loadu_si128((const __m128i*)(const void*)hk));
    __m512i prev = _mm512_setzero_si512();
    uint32_t nop = 0u;
    for (uint32_t r = ra & ~63u; r < rb; r += 64u)
    {
        uint64_t in = ~UINT64_C(0);
        in = r < ra ? in << (ra - r) : in;
        in = rb - r < 64u ? in & ((UINT64_C(1) << (rb - r)) - 1u) : in;
        const __m512i a = _mm512_permutex2var_epi8(_mm512_load_si512((const void*)(rec + r)), pick, _mm512_load_si512((const void*)(rec + r + 16u)));
        const __m512i c = _mm512_permutex2var_epi8(_mm512_load_si512((const void*)(rec + r + 32u)), pick, _mm512_load_si512((const void*)(rec + r + 48u)));
        const __m512i cls = _mm512_shuffle_i64x2(a, c, _MM_SHUFFLE(1, 0, 1, 0));
        const __m512i dst = _mm512_shuffle_i64x2(a, c, _MM_SHUFFLE(3, 2, 3, 2));
        const __mmask64 op = _mm512_cmpge_epu8_mask(cls, first) & in;
        const __m512i il = _mm512_sub_epi8(i64, _mm512_min_epu8(_mm512_max_epu8(dst, one), _mm512_set1_epi8(64)));
        __m512i h = _mm512_maskz_mov_epi8(op, one);
        __m512i last;
#define WFB_RELAX h = _mm512_maskz_add_epi8(op, _mm512_max_epu8(_mm512_permutex2var_epi8(prev, il, h), _mm512_permutex2var_epi8(prev, ir, h)), one);
        WFB_RELAX
        WFB_RELAX
        WFB_RELAX
        WFB_RELAX
        do
        {
            WFB_RELAX
            last = h;
            WFB_RELAX
        } while (BUSTER_UNLIKELY(_mm512_cmpneq_epi8_mask(last, h) != 0u));
#undef WFB_RELAX
        prev = h;
        _mm512_store_si512((void*)(nh + r), h);
        const __m512i hc = _mm512_min_epu8(h, _mm512_set1_epi8(10));
        const __m512i key = _mm512_adds_epu8(_mm512_shuffle_epi8(hkey, hc), _mm512_sub_epi8(cls, first));
        _mm512_storeu_si512((void*)(b->key + nop), _mm512_maskz_compress_epi8(op, key));
        nop = wfb_emit_pos(b->ops, nop, (uint64_t)op, r);
    }
    b->nop = nop;
}

// Operands more than 63 nodes away: one scalar pass.
BUSTER_WF_COLD static void wfb_heights_far(WfbCtx* b)
{
    static const uint8_t hk[16] = {0, 0, 28, 56, 84, 112, 140, 168, 196, 224, 255, 255, 255, 255, 255, 255};
    const uint32_t nop = b->nop;
    for (uint32_t i = 0u; i < nop; i += 1u)
    {
        const uint32_t r = b->ops[i];
        const uint32_t c = (b->rec[r] >> 16) & 255u;
        const uint32_t p = b->rec[r] & 0xffffu;
        uint32_t left = r - (b->rec[r] >> 24);
        if ((b->rec[r] >> 24) == 255u)
        {
            if (c >= WFB_FIRST_INFIX && c < WFB_FIRST_UNARY)
            {
                left = (uint32_t)b->base[p + 1u] - 1u;
            }
            else if (c == WFB_C_ARG)
            {
                left = (uint32_t)b->base[(uint32_t)b->lt[p] + 1u] - 1u;
            }
            else if (c == WFB_C_CALL)
            {
                left = (uint32_t)b->base[(uint32_t)b->call[b->cidx[p]].psep + 1u] - 1u;
            }
        }
        const uint32_t hl = left < r ? b->nh[left] : 0u;
        const uint32_t hr = b->nh[(ptrdiff_t)r - 1];
        const uint32_t h = (hl > hr ? hl : hr) + 1u;
        b->nh[r] = (uint8_t)(h < 200u ? h : 200u);
        b->key[i] = (uint8_t)(h < 10u ? hk[h] + c - WFB_FIRST_OP : 255u);
    }
}

static void wfb_sort(WfbCtx* restrict b)
{
    const uint32_t nop = b->nop;
    uint32_t* const cnt = b->bucket;
    memset(cnt, 0, sizeof(b->bucket));
    const uint8_t* const key = b->key;
    for (uint32_t i = 0u; i < nop; i += 1u)
    {
        cnt[key[i] + 1u] += 1u;
    }
    uint32_t sum = 0u;
    for (uint32_t k = 0u; k <= WFB_KEYS; k += 1u)
    {
        sum += cnt[k];
        cnt[k] = sum;
    }
    const uint16_t* const ops = b->ops;
    uint16_t* const order = b->order;
    for (uint32_t i = 0u; i < nop; i += 1u)
    {
        const uint32_t k = key[i];
        const uint32_t at = cnt[k];
        cnt[k] = at + 1u;
        order[at] = ops[i];
    }
    // cnt[k] is now the end of bucket k.
}

// ---------------------------------------------------------------------------------------------------------------------
// Kernels. Every node of a bucket has its operands' values ready; a kernel writes the node's mops and value.

typedef struct WfbOut
{
    uint32_t n;
    uint64_t m[60];
} WfbOut;

static uint32_t wfb_fn_of(const WfbCtx* b, uint32_t r)
{
    uint32_t lo = 0u;
    uint32_t hi = b->nfn;
    while (hi - lo > 1u)
    {
        const uint32_t mid = (lo + hi) >> 1;
        if (b->fn[mid].r0 <= r)
        {
            lo = mid;
        }
        else
        {
            hi = mid;
        }
    }
    return lo;
}

BUSTER_WF_COLD static void wfb_fail_at(WfbCtx* b, uint32_t r, uint32_t why)
{
    wfb_fail(&b->fn[wfb_fn_of(b, r)], why);
}

WFB_INLINE uint32_t wfb_tgt(uint32_t a)
{
    return (a & WFB_AT_ROOT) != 0u ? a >> 4 : (uint32_t)wf_sreg[a & 7u];
}

WFB_INLINE uint64_t wfb_mop(uint32_t lo, uint32_t hi)
{
    return (uint64_t)lo | ((uint64_t)hi << 32);
}

// Stores a node's mops into its slots, or into the arena behind a marker.
static void wfb_put(WfbCtx* b, uint32_t r, const uint64_t* mops, uint32_t n)
{
    const uint32_t s = b->sb[r];
    const uint32_t cap = b->sb[r + 1u] - s;
    if (n <= cap)
    {
        for (uint32_t i = 0u; i < n; i += 1u)
        {
            b->m[s + i] = mops[i];
        }
        b->ccp[r] = s + n - 1u;
    }
    else
    {
        const uint32_t at = b->narena;
        memcpy(b->m + WFB_MAX_SLOT + at, mops, (size_t)n * sizeof(uint64_t));
        b->narena = at + n;
        b->m[s] = wfb_marker(at, n);
        b->ccp[r] = WFB_MAX_SLOT + at + n - 1u;
        if (cap == 0u)
        {
            wfb_fail_at(b, r, WFB_WHY_SIZE);
        }
    }
}

// Adds mops after everything node r has emitted.
static void wfb_append(WfbCtx* b, uint32_t r, const uint64_t* mops, uint32_t n)
{
    const uint32_t s = b->sb[r];
    const uint32_t e = b->sb[r + 1u];
    const uint32_t at = b->narena;
    uint64_t* const out = b->m + WFB_MAX_SLOT + at;
    uint32_t k = 0u;
    for (uint32_t i = s; i < e; i += 1u)
    {
        const uint64_t v = b->m[i];
        if ((v & WFB_OVF) != 0u && (v & WFB_OVF_STEP) == 0u)
        {
            const uint32_t cnt = (uint32_t)v & 0xffffffu;
            memcpy(out + k, b->m + WFB_MAX_SLOT + (v >> 32), (size_t)cnt * sizeof(uint64_t));
            k += cnt;
        }
        else if (v != 0u)
        {
            out[k++] = v;
        }
        b->m[i] = 0u;
    }
    memcpy(out + k, mops, (size_t)n * sizeof(uint64_t));
    k += n;
    b->narena = at + k;
    if (s == e)
    {
        wfb_fail_at(b, r, WFB_WHY_SIZE);
    }
    else
    {
        b->m[s] = wfb_marker(at, k);
    }
}

// The scalar path's helpers must not move the frame or .rodata: the walk has laid both out already.
typedef struct WfbGuard
{
    uint32_t mc0;
    int32_t slot;
    uint32_t rodata;
} WfbGuard;

WFB_INLINE WfbGuard wfb_guard(const WfEngine* eng)
{
    return (WfbGuard){ .mc0 = eng->mop_count, .slot = eng->fn_next_slot, .rodata = eng->rodata_used };
}

static void wfb_take(WfEngine* eng, WfbCtx* b, uint32_t r, WfbGuard g)
{
    if (BUSTER_UNLIKELY(eng->fn_next_slot != g.slot || eng->rodata_used != g.rodata))
    {
        eng->fn_next_slot = g.slot;
        eng->rodata_used = g.rodata;
        wfb_fail_at(b, r, WFB_WHY_STATE);
    }
    wfb_put(b, r, eng->mops + g.mc0, eng->mop_count - g.mc0);
    eng->mop_count = g.mc0;
}

static void wfb_take_out(WfEngine* eng, WfbCtx* b, uint32_t r, WfbGuard g, WfbOut* o)
{
    if (BUSTER_UNLIKELY(eng->fn_next_slot != g.slot || eng->rodata_used != g.rodata))
    {
        eng->fn_next_slot = g.slot;
        eng->rodata_used = g.rodata;
        wfb_fail_at(b, r, WFB_WHY_STATE);
    }
    const uint32_t n = eng->mop_count - g.mc0;
    if (o->n + n <= 48u)
    {
        memcpy(o->m + o->n, eng->mops + g.mc0, (size_t)n * sizeof(uint64_t));
        o->n += n;
    }
    else
    {
        wfb_fail_at(b, r, WFB_WHY_SIZE);
    }
    eng->mop_count = g.mc0;
}

WFB_INLINE void wfb_o(WfbOut* o, uint32_t lo, uint32_t hi)
{
    o->m[o->n] = wfb_mop(lo, hi);
    o->n += 1u;
}

// wf_emit_load_lval.
static void wfb_o_load(WfEngine* eng, WfbCtx* b, uint32_t r, WfbOut* o, WfVal v, uint32_t reg)
{
    const uint32_t vlo = (uint32_t)v;
    if ((vlo & 63u) != reg)
    {
        const uint32_t ty = vlo >> 8;
        const bool is_lval = (vlo & (uint32_t)BUSTER_WF_VAL_LVAL) != 0u;
        const bool is_ptr = (ty & BUSTER_WF_TY_PTR_MASK) != 0u;
        if (BUSTER_UNLIKELY(is_lval && !is_ptr && (ty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_BITFIELD)) == BUSTER_WF_TY_BITFIELD))
        {
            const WfbGuard g = wfb_guard(eng);
            wf_emit_load_lval(eng, v, (uint8_t)reg);
            wfb_take_out(eng, b, r, g, o);
        }
        else
        {
            const bool is_arr = is_lval && (ty & BUSTER_WF_TY_ARRAY) != 0u;
            const uint32_t disp = (uint32_t)(v >> 32);
            const uint32_t tcls = is_ptr ? 3u : (ty & 7u);
            const uint32_t op = is_arr ? (WF_MOP_LEA_DISP | (3u << 6)) : wf_load_mop_lut[(((vlo >> 4) & 3u) << 3) | tcls];
            o->m[o->n] = wfb_mop(op | (reg << 8) | ((vlo & 15u) << 12), disp);
            o->n += (uint32_t)(!is_arr || disp != 0u || (vlo & 15u) != reg);
        }
    }
}

// wf_load_widen_warm.
static void wfb_o_widen(WfEngine* eng, WfbCtx* b, uint32_t r, WfbOut* o, WfVal v, uint32_t reg, bool widen64)
{
    wfb_o_load(eng, b, r, o, v, reg);
    if (widen64)
    {
        const uint32_t ty = wf_val_type(v);
        const bool uns = (ty & BUSTER_WF_TY_UNSIGNED) != 0u;
        if ((ty & BUSTER_WF_TY_PTR_MASK) == 0u && (ty & 3u) < 3u && (!uns || ((uint32_t)v & 0x3fu) == reg))
        {
            wfb_o(o, (uns ? (WF_MOP_MOV_RR | (2u << 6)) : (WF_MOP_MOVSXD_RR | (3u << 6))) | (reg << 8) | (reg << 12), 0u);
        }
    }
}

static void wfb_o_narrow(WfbOut* o, uint32_t ty, uint32_t reg)
{
    const uint32_t sz = ty & 3u;
    if (sz < 2u)
    {
        const bool uns = (ty & BUSTER_WF_TY_UNSIGNED) != 0u;
        const uint32_t xm = sz == 0u ? (uns ? WF_MOP_MOVZX8_RR : WF_MOP_MOVSX8_RR) : (uns ? WF_MOP_MOVZX16_RR : WF_MOP_MOVSX16_RR);
        wfb_o(o, xm | (2u << 6) | (reg << 8) | (reg << 12), 0u);
    }
}

WFB_INLINE void wfb_o_store(WfbOut* o, uint32_t lsz, uint32_t src, uint32_t base, int32_t disp)
{
    wfb_o(o, ((UINT32_C(0xE4A4A6A5) >> ((lsz & 3u) << 3)) & 0xffu) | (src << 8) | (base << 12), (uint32_t)disp);
}

// The left operand of an operator that holds it on the value stack: a value still in rax, rcx or rdx moves to its slot's
// register, in the last mop slot of the node that made it, which such a node never fills.
WFB_INLINE uint64_t wfb_left(WfbCtx* b, uint32_t l, uint32_t s)
{
    uint64_t v = b->val[l];
    if (BUSTER_UNLIKELY(((uint32_t)v & 0x6fu) <= WF_REG_RDX))
    {
        const uint32_t nr = wf_sreg[s];
        const uint32_t at = b->sb[l + 1u] - 1u;
        const uint64_t mop = wf_mop_pack(WF_MOP_MOV_RR, 3u, nr, (uint32_t)v & 15u, 0u, 0u, 0);
        if (b->sb[l + 1u] != b->sb[l] && b->m[at] == 0u)
        {
            b->m[at] = mop;
        }
        else
        {
            wfb_append(b, l, &mop, 1u);
        }
        v = (v & ~UINT64_C(15)) | (uint64_t)nr;
        b->val[l] = v;
    }
    return v;
}

typedef void (*WfbKernel)(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n);

// Leaves that emit: strings and names that are not locals.
static void wfb_k_leaf(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint32_t rc = b->rec[r];
        if (rc == 0u)
        {
            continue;
        }
        const uint32_t p = rc & 0xffffu;
        const uint64_t v = b->val[r];
        const uint32_t sv = wf_sreg[b->at[r] & 7u];
        const uint32_t s = b->sb[r];
        if (((uint32_t)v & 0xffu) == (uint32_t)(BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM))
        {
            b->m[s] = wfb_mop(WF_MOP_LEA_RIP | (3u << 6) | (sv << 8) | (1u << 16) | (BUSTER_WF_MOP_FLAG_RELOC << 20), (uint32_t)(v >> 32));
            b->val[r] = wf_val_pack((uint8_t)sv, 0u, wf_ty_ptr(wf_ty_scalar(0u, false), 0u), 0);
            continue;
        }
        const uint32_t id = b->data[p];
        const uint32_t bk = wf_bind_sym_kind(v);
        if ((uint32_t)(bk - WF_SYM_GLOBAL_DATA) <= 3u)
        {
            const uint32_t bty = wf_val_type(v);
            const uint32_t bsym = bk == WF_SYM_FUNC ? 0u : (uint32_t)(v >> 32);
            const uint32_t sym = bsym != 0u ? bsym : eng->ident_sym_idx[id];
            b->m[s] = wfb_mop(WF_MOP_LEA_RIP | (3u << 6) | (sv << 8) | (BUSTER_WF_MOP_FLAG_RELOC << 20), sym);
            if (bk == WF_SYM_FUNC)
            {
                b->val[r] = wf_val_pack((uint8_t)sv, 0u, wf_ty_fnptr_fn_bind_cold(eng, id, v), 0);
            }
            else
            {
                b->val[r] = wf_val_pack((uint8_t)sv, (bty & BUSTER_WF_TY_ARRAY) != 0u ? 0u : BUSTER_WF_VAL_LVAL, bty, 0);
            }
        }
        else if (bk == WF_SYM_ENUM_CONST)
        {
            const WfbGuard g = wfb_guard(eng);
            b->val[r] = wf_leaf_slow(eng, b->t0 + p, (uint8_t)sv);
            wfb_take(eng, b, r, g);
        }
        else
        {
            wfb_fail_at(b, r, WFB_WHY_LEAF);
        }
    }
}

static void wfb_k_memb(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint32_t p = b->rec[r] & 0xffffu;
        const uint64_t v = b->val[(ptrdiff_t)r - 1];
        const uint32_t lo = (uint32_t)v;
        const uint32_t is_arr = (uint32_t)(b->kind[p - 1u] == WF_TOK_ARROW);
        const uint32_t fid = b->data[p];
        uint32_t sv = wf_sreg[b->at[r] & 7u];
        const uint32_t base0 = lo & 15u;
        if (BUSTER_UNLIKELY(is_arr != 0u && (lo & (uint32_t)(BUSTER_WF_VAL_IMM | (BUSTER_WF_TY_ARRAY << 8))) != 0u))
        {
            const WfVal mf = wf_member_lookup(eng, wf_val_arrow_struct_id(eng, v), fid);
            b->cc[r] = 0u;
            if (!wf_val_is_lval(v))
            {
                b->val[r] = mf | (uint64_t)base0;
            }
            else
            {
                const uint64_t disp = (uint64_t)(int64_t)wf_val_disp(mf) + (uint64_t)(int64_t)wf_val_disp(v);
                b->val[r] = (uint64_t)((uint32_t)mf | base0 | (lo & (uint32_t)BUSTER_WF_VAL_STACK)) | (disp << 32);
                if (!wf_disp_fits32(disp))
                {
                    wfb_fail_at(b, r, WFB_WHY_TYPE);
                }
            }
            continue;
        }
        const WfVal mf = wf_member_lookup(eng, wf_val_struct_id(v), fid);
        const uint32_t need_ld = is_arr & (lo >> 4) & 1u;
        const uint32_t hint = b->cc[r];
        if (BUSTER_UNLIKELY(hint != 0u))
        {
            // The whole argument is `p->f`: a plain member loads p through the argument's own register.
            const uint32_t pty = lo >> 8;
            const uint32_t mty = wf_val_type(mf);
            const uint32_t rm = (mty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
            const bool direct = (lo & (uint32_t)BUSTER_WF_VAL_FAST_LOCAL) != 0u && (pty & BUSTER_WF_TY_STRUCT) != 0u && (pty & BUSTER_WF_TY_ARRAY) == 0u &&
                                (pty & BUSTER_WF_TY_PTR_MASK) == (1u << BUSTER_WF_TY_PTR_SHIFT) && (mty & rm) == 0u;
            sv = direct ? hint & 15u : sv;
            b->cc[r] = 0u;
        }
        const uint64_t ld = wfb_mop(WF_MOP_LOAD_DISP | (3u << 6) | (sv << 8) | (base0 << 12), (uint32_t)(v >> 32));
        b->m[b->sb[r]] = need_ld != 0u ? ld : 0u;
        const uint32_t base = need_ld != 0u ? sv : base0;
        const uint32_t add = is_arr != 0u ? 0u : (uint32_t)(v >> 32);
        const uint32_t fl = is_arr != 0u ? 0u : lo & (uint32_t)BUSTER_WF_VAL_STACK;
        b->val[r] = (uint64_t)((uint32_t)mf | base | fl) | ((uint64_t)((uint32_t)wf_val_disp(mf) + add) << 32);
    }
}

static void wfb_k_index(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint32_t rc = b->rec[r];
        const uint32_t p = rc & 0xffffu;
        const uint32_t l = r - (rc >> 24);
        const uint64_t v = b->val[l];
        const uint64_t iv = b->val[r - 1u];
        const uint32_t sv = wf_sreg[b->at[r] & 7u];
        const uint32_t bty = wf_val_type(v);
        const uint32_t mode = b->lt[p]; // 1 single constant or variable, 0 expression, 2 expression with the base spilled
        const bool ok_ptr = !wf_val_is_imm(v) && (bty & BUSTER_WF_TY_PTR_MASK) != 0u && !wf_ty_is_ptr_wide(bty) &&
                            ((bty & BUSTER_WF_TY_VOID) == 0u || wf_ty_arr_id(bty) != 0u);
        if (BUSTER_UNLIKELY(!ok_ptr || (rc >> 24) == 255u))
        {
            b->val[r] = wf_val_pack(0u, BUSTER_WF_VAL_LVAL, 2u, 0);
            wfb_fail_at(b, r, WFB_WHY_TYPE);
            continue;
        }
        WfbOut o;
        o.n = 0u;
        const uint32_t stride = wf_ptr_stride_warm(eng, bty);
        const uint32_t elem = wf_ty_deref_ext(eng, bty);
        const uint32_t base_op = ((bty & BUSTER_WF_TY_ARRAY) != 0u ? WF_MOP_LEA_DISP : WF_MOP_LOAD_DISP) | (3u << 6);
        const uint32_t ity = wf_val_type(iv);
        uint32_t br = (uint32_t)v & 15u;
        const bool is_lv = (v & BUSTER_WF_VAL_LVAL) != 0u;
        int32_t spill = 0;
        if (mode == 2u)
        {
            spill = (int32_t)b->ccp[r];
            WfbOut sp;
            sp.n = 0u;
            uint32_t from = br;
            if (is_lv)
            {
                wfb_o(&sp, base_op | ((uint32_t)WF_REG_R11 << 8) | (br << 12), (uint32_t)(v >> 32));
                from = WF_REG_R11;
            }
            wfb_o(&sp, WF_MOP_STORE_DISP | (3u << 6) | (from << 8) | ((uint32_t)WF_REG_RBP << 12), (uint32_t)spill);
            wfb_append(b, l, sp.m, sp.n);
        }
        if (mode != 1u)
        {
            // The walk predicted where the base lives; check it.
            const bool vol = !wf_val_is_stack(v) && br != WF_REG_RBX && br < WF_REG_R12;
            const bool stays = vol && !is_lv && br >= WF_REG_R8 && br <= WF_REG_R10;
            if (vol != (mode >= 2u) || stays != (mode == 3u))
            {
                wfb_fail_at(b, r, WFB_WHY_INDEX_FORM);
            }
        }
        if (wf_val_is_imm(iv) && ((ity & ~7u) == 0u || wf_ty_is_bool(ity)))
        {
            uint32_t fl = (uint32_t)BUSTER_WF_VAL_LVAL;
            uint64_t disp = wf_imm_to_u64(iv, ity) * (uint64_t)stride;
            if (spill != 0)
            {
                wfb_o(&o, WF_MOP_LOAD_DISP | (3u << 6) | (sv << 8) | ((uint32_t)WF_REG_RBP << 12), (uint32_t)spill);
                br = sv;
            }
            else if (is_lv)
            {
                if ((bty & BUSTER_WF_TY_ARRAY) != 0u)
                {
                    fl |= (uint32_t)v & (uint32_t)BUSTER_WF_VAL_STACK;
                    disp += (uint64_t)(int64_t)wf_val_disp(v);
                }
                else
                {
                    wfb_o(&o, WF_MOP_LOAD_DISP | (3u << 6) | (sv << 8) | (br << 12), (uint32_t)(v >> 32));
                    br = sv;
                }
            }
            if (!wf_disp_fits32(disp) || !wf_disp_fits32(disp + (uint64_t)stride))
            {
                wfb_fail_at(b, r, WFB_WHY_TYPE);
            }
            b->val[r] = wf_val_pack((uint8_t)br, fl, elem, (int32_t)disp);
        }
        else
        {
            wfb_o_widen(eng, b, r, &o, iv, WF_REG_R11, true);
            if (spill != 0)
            {
                wfb_o(&o, WF_MOP_LOAD_DISP | (3u << 6) | (sv << 8) | ((uint32_t)WF_REG_RBP << 12), (uint32_t)spill);
                br = sv;
            }
            else if (is_lv)
            {
                wfb_o(&o, base_op | (sv << 8) | (br << 12), (uint32_t)(v >> 32));
                br = sv;
            }
            if (stride - 1u < 8u && (stride & (stride - 1u)) == 0u)
            {
                wfb_o(&o, WF_MOP_LEA_SIB | ((uint32_t)__builtin_ctz(stride) << 6) | (sv << 8) | (br << 12) | ((uint32_t)WF_REG_R11 << 16), 0u);
            }
            else
            {
                if (stride > 1u && (stride & (stride - 1u)) == 0u)
                {
                    wfb_o(&o, WF_MOP_SHL_RI | (3u << 6) | ((uint32_t)WF_REG_R11 << 8), (uint32_t)__builtin_ctz(stride));
                }
                else
                {
                    wfb_o(&o, WF_MOP_IMUL_RI | (3u << 6) | ((uint32_t)WF_REG_R11 << 8) | ((uint32_t)WF_REG_R11 << 12), stride);
                }
                if (br != sv)
                {
                    wfb_o(&o, WF_MOP_MOV_RR | (3u << 6) | (sv << 8) | (br << 12), 0u);
                }
                wfb_o(&o, WF_MOP_ADD_RR | (3u << 6) | (sv << 8) | ((uint32_t)WF_REG_R11 << 12), 0u);
            }
            b->val[r] = wf_val_pack((uint8_t)sv, BUSTER_WF_VAL_LVAL, elem, 0);
        }
        wfb_put(b, r, o.m, o.n);
    }
}

// The end of an argument that was evaluated: into its register, or rax, and to its frame slot when others follow.
static void wfb_arg_end(WfEngine* eng, WfbCtx* b, uint32_t r, WfbOut* o, const WfbCall* cl, uint32_t a, WfVal v)
{
    const uint64_t bv = cl->bv;
    const uint32_t p64 = wf_bind_fn_p64_mask(bv);
    const uint32_t sig = wf_bind_fn_sig(bv);
    const bool narrow_fn = (bv & BUSTER_WF_FUNC_NARROW_BIT) != 0u;
    const uint32_t narrow_mask = narrow_fn ? wf_bind_fn_narrow_mask(bv) : 0u;
    const uint32_t reg = a == cl->first_nl ? (uint32_t)wf_arg_regs[a] : (uint32_t)WF_REG_RAX;
    const uint32_t aty = wf_val_type(v);
    const bool rare_t = (aty & ~7u) != 0u && ((aty & BUSTER_WF_TY_PTR_MASK) == 0u || (aty & BUSTER_WF_TY_ARRAY) != 0u);
    const bool narrow = ((narrow_mask >> a) & 1u) != 0u;
    if (BUSTER_UNLIKELY(rare_t || narrow))
    {
        const WfbGuard g = wfb_guard(eng);
        if (rare_t)
        {
            wf_emit_call_arg_coerce_cold(eng, v, a, sig, p64, (uint8_t)reg);
            if (narrow)
            {
                wf_call_arg_narrow_cold(eng, sig, a, v, (uint8_t)reg);
            }
        }
        else
        {
            wf_call_arg_load_narrow_cold(eng, sig, a, v, (uint8_t)reg);
        }
        wfb_take_out(eng, b, r, g, o);
    }
    else
    {
        wfb_o_widen(eng, b, r, o, v, reg, ((p64 >> a) & 1u) != 0u);
    }
    if (cl->nl >= 2u)
    {
        wfb_o(o, WF_MOP_STORE_DISP | (3u << 6) | (reg << 8) | ((uint32_t)WF_REG_RBP << 12), (uint32_t)cl->slot[a]);
    }
}

static void wfb_k_arg(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint32_t p = b->rec[r] & 0xffffu;
        const WfbCall* const cl = &b->call[b->cidx[wfb_end_of(b, p)]];
        uint32_t a = 0u;
        while (a < 7u && cl->end[a] != p)
        {
            a += 1u;
        }
        if (((cl->leaf >> a) & 1u) == 0u)
        {
            WfbOut o;
            o.n = 0u;
            wfb_arg_end(eng, b, r, &o, cl, a, b->val[r - 1u]);
            wfb_put(b, r, o.m, o.n);
        }
    }
}

static void wfb_k_call(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint32_t p = b->rec[r] & 0xffffu;
        const WfbCall* const cl = &b->call[b->cidx[p]];
        const uint64_t bv = cl->bv;
        const uint32_t na = cl->nargs;
        const uint32_t s = b->at[r] & 7u;
        const uint32_t dst = s == 0u ? (uint32_t)WF_REG_RAX : (uint32_t)wf_sreg[s];
        const uint32_t p64 = wf_bind_fn_p64_mask(bv);
        const uint32_t sig = wf_bind_fn_sig(bv);
        const bool narrow_fn = (bv & BUSTER_WF_FUNC_NARROW_BIT) != 0u;
        const uint32_t narrow_mask = narrow_fn ? wf_bind_fn_narrow_mask(bv) : 0u;
        const bool multi = cl->nl >= 2u;
        WfbOut o;
        o.n = 0u;
        if (na != 0u && ((cl->leaf >> (na - 1u)) & 1u) == 0u)
        {
            wfb_arg_end(eng, b, r, &o, cl, na - 1u, b->val[r - 1u]);
        }
        uint32_t t = (uint32_t)cl->open + 1u;
        for (uint32_t a = 0u; a < na; a += 1u)
        {
            const uint32_t areg = wf_arg_regs[a];
            if (((cl->leaf >> a) & 1u) == 0u)
            {
                if (multi)
                {
                    wfb_o(&o, WF_MOP_LOAD_DISP | (3u << 6) | (areg << 8) | ((uint32_t)WF_REG_RBP << 12), (uint32_t)cl->slot[a]);
                }
            }
            else
            {
                const uint64_t av = b->val[b->base[t]];
                const uint32_t ab = (uint32_t)av;
                const uint32_t aty = ab >> 8;
                const uint32_t w = (p64 >> a) & 1u;
                if ((ab & 0x30u) == 0x30u)
                {
                    wfb_o(&o, WF_MOP_LEA_RIP | (3u << 6) | (areg << 8) | (1u << 16) | (BUSTER_WF_MOP_FLAG_RELOC << 20), (uint32_t)(av >> 32));
                    if (((narrow_mask >> a) & 1u) != 0u)
                    {
                        wfb_fail_at(b, r, WFB_WHY_TYPE);
                    }
                }
                else if (((narrow_mask >> a) & 1u) != 0u)
                {
                    const WfbGuard g = wfb_guard(eng);
                    wf_call_arg_load_narrow_cold(eng, sig, a, av, (uint8_t)areg);
                    wfb_take_out(eng, b, r, g, &o);
                }
                else if (multi)
                {
                    if ((ab & (uint32_t)BUSTER_WF_VAL_IMM) != 0u && w != 0u)
                    {
                        wfb_o(&o, WF_MOP_MOV_RI32 | (3u << 6) | (areg << 8), (uint32_t)(av >> 32));
                    }
                    else
                    {
                        wfb_o_widen(eng, b, r, &o, av, areg, w != 0u);
                    }
                }
                else
                {
                    const uint32_t tcls = (aty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (aty & 7u);
                    const uint32_t ld = (w != 0u && (ab & (uint32_t)BUSTER_WF_VAL_IMM) != 0u) ? (WF_MOP_MOV_RI32 | (3u << 6)) : wf_load_mop_lut[(((ab >> 4) & 3u) << 3) | tcls];
                    o.m[o.n] = wfb_mop(ld | (areg << 8) | ((ab & 15u) << 12), (uint32_t)(av >> 32));
                    o.n += (uint32_t)((ab & 0x3fu) != areg);
                    if (w != 0u && (ab & (uint32_t)BUSTER_WF_VAL_IMM) == 0u && (aty & BUSTER_WF_TY_PTR_MASK) == 0u && (aty & 3u) < 3u)
                    {
                        const bool uns = (aty & BUSTER_WF_TY_UNSIGNED) != 0u;
                        wfb_o(&o, (uns ? (WF_MOP_MOV_RR | (2u << 6)) : (WF_MOP_MOVSXD_RR | (3u << 6))) | (areg << 8) | (areg << 12), 0u);
                    }
                }
            }
            t = (uint32_t)cl->end[a] + 1u;
        }
        wfb_o(&o, WF_MOP_CALL_REL32 | (3u << 6) | (BUSTER_WF_MOP_FLAG_RELOC << 20), eng->ident_sym_idx[cl->id]);
        const uint32_t rty = wf_val_type(bv);
        if (BUSTER_UNLIKELY((rty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PTR_MASK)) == BUSTER_WF_TY_STRUCT))
        {
            wfb_fail_at(b, r, WFB_WHY_TYPE);
        }
        else if (narrow_fn && wf_ty_is_narrow_int(rty))
        {
            const WfbGuard g = wfb_guard(eng);
            wf_emit_call_ret_narrow_cold(eng, rty, (uint8_t)dst);
            wfb_take_out(eng, b, r, g, &o);
        }
        else if (dst != WF_REG_RAX)
        {
            wfb_o(&o, WF_MOP_MOV_RR | (3u << 6) | (dst << 8), 0u);
        }
        b->val[r] = wf_val_pack((uint8_t)dst, 0u, rty, 0);
        wfb_put(b, r, o.m, o.n);
    }
}

static void wfb_k_post(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint32_t p = b->rec[r] & 0xffffu;
        const uint64_t v = b->val[r - 1u];
        const bool inc = b->kind[p] == WF_TOK_INC;
        const uint8_t sv = wf_sreg[b->at[r] & 7u];
        const WfbGuard g = wfb_guard(eng);
        const WfVal x = wf_emit_incdec_warm(eng, v, 2u | (uint32_t)inc, sv);
        b->val[r] = x != UINT64_MAX ? x : wf_emit_post_incdec_cold(eng, v, inc, sv);
        wfb_take(eng, b, r, g);
    }
}

// A value tested and branched on: wf_emit_sc_branch_warm. A comparison's setcc becomes the branch.
static void wfb_branch(WfEngine* eng, WfbCtx* b, uint32_t r, uint32_t child, uint32_t treg, bool jump_true, uint32_t lbl, WfbOut* o)
{
    const uint64_t v = b->val[child];
    const uint32_t vcc = b->cc[child];
    if (vcc != 0u)
    {
        const uint32_t jcc = jump_true ? vcc : (vcc ^ 1u);
        b->m[b->ccp[child]] = wf_mop_pack(WF_MOP_JCC_REL32, 2u, 0u, 0u, jcc, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)lbl);
    }
    else
    {
        const uint32_t vty = wf_val_type(v);
        if (BUSTER_UNLIKELY(wf_ty_is_float(vty) || wf_ty_is_ldouble(vty) || wf_ty_is_i128(vty) ||
                            (vty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PTR_MASK)) == BUSTER_WF_TY_STRUCT))
        {
            const WfbGuard g = wfb_guard(eng);
            wf_emit_sc_branch_warm(eng, v, 0u, (uint8_t)treg, jump_true, lbl);
            wfb_take_out(eng, b, r, g, o);
        }
        else
        {
            uint32_t tr = treg;
            if ((v & (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) == 0u)
            {
                tr = (uint32_t)v & 15u;
            }
            else
            {
                wfb_o_load(eng, b, r, o, v, treg);
            }
            const uint32_t rsz = wf_ty_size_log2(vty) < 2u ? 2u : wf_ty_size_log2(vty);
            wfb_o(o, WF_MOP_TEST_RR | (rsz << 6) | (tr << 8) | (tr << 12), 0u);
            wfb_o(o, WF_MOP_JCC_REL32 | (2u << 6) | ((uint32_t)(jump_true ? WF_CC_NE : WF_CC_E) << 16) | (BUSTER_WF_MOP_FLAG_BRANCH << 20), lbl);
        }
    }
}

static void wfb_k_scpush(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint64_t in = b->val[r];
        WfbOut o;
        o.n = 0u;
        wfb_branch(eng, b, r, r - 1u, wf_sreg[b->at[r] & 7u], ((in >> 34) & 1u) != 0u, (uint32_t)in, &o);
        wfb_put(b, r, o.m, o.n);
        b->val[r] = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, 0);
    }
}

static void wfb_k_qpush(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        WfbOut o;
        o.n = 0u;
        wfb_branch(eng, b, r, r - 1u, wf_sreg[b->at[r] & 7u], false, (uint32_t)b->val[r], &o);
        wfb_put(b, r, o.m, o.n);
        b->val[r] = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, 0);
    }
}

static void wfb_k_cpush(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint32_t p = b->rec[r] & 0xffffu;
        const uint64_t in = b->val[r];
        const uint32_t lbl_false = (uint32_t)in;
        const uint32_t lbl_end = (uint32_t)(in >> 32);
        const uint32_t a = b->at[r];
        // The destination itself when the conditional is the whole expression and no paren is open around it.
        const uint32_t e = wfb_end_of(b, p);
        const bool paren = b->kind[e] == WF_TOK_RPAREN && b->ocls[e] == WFB_C_NONE;
        const uint32_t treg = (a & WFB_AT_ROOT) != 0u && !paren ? a >> 4 : (uint32_t)wf_sreg[a & 7u];
        const uint64_t v = b->val[r - 1u];
        const uint32_t tty = wf_val_type(v);
        WfbOut o;
        o.n = 0u;
        if (BUSTER_UNLIKELY(wf_ty_tern_in_memory(tty)))
        {
            const WfbGuard g = wfb_guard(eng);
            wf_emit_tern_addr(eng, v, (uint8_t)treg);
            wfb_take_out(eng, b, r, g, &o);
        }
        else
        {
            wfb_o_load(eng, b, r, &o, v, treg);
        }
        o.m[o.n++] = WFB_JMP_MOP(lbl_end);
        o.m[o.n++] = WFB_LABEL_MOP(lbl_false);
        const uint64_t nonneg = (wf_val_is_imm(v) && wf_val_disp(v) >= 0) ? 0x10u : 0u;
        b->val[r] = ((uint64_t)lbl_end << 32) | ((uint64_t)(tty & BUSTER_WF_TY_MASK) << 8) | nonneg | (uint64_t)treg;
        wfb_put(b, r, o.m, o.n);
    }
}

static void wfb_k_tred(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint64_t saved = b->val[r - (b->rec[r] >> 24)];
        const WfbGuard g = wfb_guard(eng);
        b->val[r] = wf_expr_tern_reduce_cold(eng, saved, b->val[r - 1u]);
        wfb_take(eng, b, r, g);
    }
}

static void wfb_k_scred(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint64_t in = b->val[r];
        const bool is_or = ((in >> 34) & 1u) != 0u;
        if (((in >> 32) & 1u) != 0u)
        {
            // The same operator continues in the next node: one test of the last operand serves both.
            b->val[r] = b->val[r - 1u];
            b->cc[r] = b->cc[r - 1u];
            b->ccp[r] = b->ccp[r - 1u];
            continue;
        }
        const uint32_t tgt = wfb_tgt(b->at[r]);
        const uint64_t v = b->val[r - 1u];
        if (((in >> 33) & 1u) != 0u)
        {
            const uint32_t flbl = (uint32_t)b->val[r + 1u];
            WfbOut o;
            o.n = 0u;
            if (b->cc[r - 1u] == 0u && wf_val_is_imm(v))
            {
                if (wf_val_disp(v) == 0)
                {
                    o.m[o.n++] = WFB_JMP_MOP(flbl);
                }
            }
            else
            {
                wfb_branch(eng, b, r, r - 1u, tgt, false, flbl, &o);
            }
            if (is_or)
            {
                o.m[o.n++] = WFB_LABEL_MOP((uint32_t)in);
            }
            wfb_put(b, r, o.m, o.n);
            b->val[r] = wf_val_pack((uint8_t)tgt, 0u, 2u, 0);
            b->cc[r] = 1u;
        }
        else
        {
            const WfbGuard g = wfb_guard(eng);
            b->val[r] = wf_expr_sc_val_reduce_cold(eng, v, (uint8_t)tgt, (uint32_t)in, is_or ? 2u : 1u);
            wfb_take(eng, b, r, g);
        }
    }
}

static void wfb_k_cond(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint32_t lbl = (uint32_t)b->val[r];
        const uint64_t v = b->val[r - 1u];
        const uint32_t vcc = b->cc[r - 1u];
        if (vcc != 0u)
        {
            if (vcc != 1u)
            {
                b->m[b->ccp[r - 1u]] = wf_mop_pack(WF_MOP_JCC_REL32, 2u, 0u, 0u, vcc ^ 1u, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)lbl);
            }
        }
        else
        {
            const uint32_t vty = wf_val_type(v);
            if ((vty & BUSTER_WF_TY_PTR_MASK) != 0u || (vty & (BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_I128 | BUSTER_WF_TY_STRUCT)) == 0u)
            {
                if (wf_val_is_imm(v))
                {
                    if (wf_val_disp(v) == 0)
                    {
                        b->m[b->sb[r]] = WFB_JMP_MOP(lbl);
                    }
                }
                else
                {
                    WfbOut o;
                    o.n = 0u;
                    uint32_t reg = WF_REG_RAX;
                    if ((v & (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) == 0u)
                    {
                        reg = (uint32_t)v & 15u;
                    }
                    else
                    {
                        wfb_o_load(eng, b, r, &o, v, WF_REG_RAX);
                    }
                    const uint32_t sz = wf_ty_size_log2(vty);
                    wfb_o(&o, WF_MOP_TEST_RR | ((sz < 2u ? 2u : sz) << 6) | (reg << 8) | (reg << 12), 0u);
                    wfb_o(&o, WF_MOP_JCC_REL32 | (2u << 6) | ((uint32_t)WF_CC_E << 16) | (BUSTER_WF_MOP_FLAG_BRANCH << 20), lbl);
                    wfb_put(b, r, o.m, o.n);
                }
            }
            else
            {
                const WfbGuard g = wfb_guard(eng);
                wf_emit_cond_slow_cold(eng, v, lbl);
                wfb_take(eng, b, r, g);
            }
        }
    }
}

// The scalar evaluator's cold binary path, for everything the fast paths decline.
static void wfb_binop_cold(WfEngine* eng, WfbCtx* b, uint32_t r, uint32_t tok, uint64_t lv, uint64_t rv, uint32_t tgt)
{
    const WfbGuard g = wfb_guard(eng);
    eng->expr_io[0] = lv;
    eng->expr_io[1] = (uint64_t)tok | ((uint64_t)tgt << 8);
    eng->expr_io[2] = rv;
    b->val[r] = wf_expr_binop_io_cold(eng);
    b->cc[r] = (uint8_t)eng->expr_io[3];
    wfb_take(eng, b, r, g);
}

static void wfb_k_asg(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint32_t rc = b->rec[r];
        const uint32_t p = rc & 0xffffu;
        const uint32_t a = b->at[r];
        const uint32_t s = a & 7u;
        const uint64_t lv = wfb_left(b, r - (rc >> 24), s);
        const uint64_t rv = b->val[r - 1u];
        const uint32_t tgt = wfb_tgt(a);
        const uint32_t lo = (uint32_t)lv;
        const uint32_t ro = (uint32_t)rv;
        const uint32_t lty = lo >> 8;
        const uint32_t rty = ro >> 8;
        const uint32_t lm = (lty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
        const uint32_t rm = (rty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
        const uint32_t lsz = (lty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (lty & 3u);
        const uint32_t rsz = (rty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (rty & 3u);
        const uint32_t imm32 = (uint32_t)(rty == 2u) & (uint32_t)((ro & (uint32_t)BUSTER_WF_VAL_IMM) != 0u);
        const bool l_reg = (lo & (uint32_t)BUSTER_WF_VAL_LVAL) == 0u;
        const bool root = (a & WFB_AT_ROOT) != 0u;
        const uint32_t w_bad = (uint32_t)(lsz == 3u) & (uint32_t)(rsz != 3u) & (1u - imm32);
        // `x = y;` and `x = 1;` with nothing else store a register directly.
        const uint32_t k2 = b->kind[p + 1u];
        const bool simple = root && b->kind[p + 2u] == WF_TOK_SEMI && b->kind[p - 1u] == WF_TOK_IDENT && ((b->begin[(p - 1u) >> 6] >> ((p - 1u) & 63u)) & 1u) != 0u &&
                            (k2 == WF_TOK_INT || (k2 == WF_TOK_IDENT && (ro & (uint32_t)BUSTER_WF_VAL_FAST_LOCAL) != 0u)) &&
                            (lo & (uint32_t)BUSTER_WF_VAL_FAST_LOCAL) != 0u && b->pdep[p] == 0u;
        const uint32_t n_bad = (uint32_t)(lsz < 2u) & ((uint32_t)l_reg | (uint32_t)(!root));
        if (BUSTER_LIKELY(((lty & lm) | (rty & rm) | w_bad | n_bad) == 0u))
        {
            uint32_t sr;
            if (l_reg)
            {
                sr = lo & 15u;
            }
            else if (simple && (ro & (uint32_t)(BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) == 0u)
            {
                sr = ro & 15u;
            }
            else
            {
                sr = ((lo & (uint32_t)BUSTER_WF_VAL_STACK) != 0u || (lo & 15u) != tgt) ? tgt : (tgt == WF_REG_R11 ? (uint32_t)WF_REG_RCX : (uint32_t)WF_REG_R11);
            }
            uint64_t* const m = b->m + b->sb[r];
            const uint32_t tcls = (rty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (rty & 7u);
            const uint32_t ld = (imm32 != 0u && lsz == 3u) ? (WF_MOP_MOV_RI32 | (3u << 6)) : wf_load_mop_lut[(((ro >> 4) & 3u) << 3) | tcls];
            m[0] = (ro & 0x3fu) != sr ? wfb_mop(ld | (sr << 8) | ((ro & 15u) << 12), (uint32_t)(rv >> 32)) : 0u;
            const uint32_t st = (UINT32_C(0xE4A4A6A5) >> (lsz << 3)) & 0xffu;
            m[1] = l_reg ? 0u : wfb_mop(st | (sr << 8) | ((lo & 15u) << 12), (uint32_t)(lv >> 32));
            const bool mv = !l_reg && sr != tgt && !simple;
            m[2] = mv ? wf_mop_pack(WF_MOP_MOV_RR, lsz == 3u ? 3u : 2u, tgt, sr, 0u, 0u, 0) : 0u;
            b->val[r] = wf_val_pack((uint8_t)(mv ? tgt : sr), 0u, lty, 0);
        }
        else
        {
            wfb_binop_cold(eng, b, r, WF_TOK_ASSIGN, lv, rv, tgt);
        }
    }
}

static void wfb_k_alu(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint32_t rc = b->rec[r];
        const uint32_t p = rc & 0xffffu;
        const uint32_t a = b->at[r];
        const uint64_t lv = wfb_left(b, r - (rc >> 24), a & 7u);
        const uint64_t rv = b->val[r - 1u];
        const uint32_t tgt = wfb_tgt(a);
        const uint32_t lo = (uint32_t)lv;
        const uint32_t ro = (uint32_t)rv;
        const uint32_t lty = lo >> 8;
        const uint32_t rty = ro >> 8;
        const uint32_t tok = b->kind[p];
        const uint32_t op_idx = tok >= WF_TOK_BITOR && tok <= WF_TOK_STAR ? tok - WF_TOK_BITOR : 15u;
        const uint32_t opw = wf_binop_op64[op_idx | (ro & 0x30u)];
        const bool is_cmp = (opw & BUSTER_WF_BCMP) != 0u;
        const uint32_t l_eff = (lty & BUSTER_WF_TY_PTR_MASK) != 0u ? 7u : ((lty & 3u) < 2u ? 2u : (lty & 7u));
        const uint32_t r_eff = (rty & BUSTER_WF_TY_PTR_MASK) != 0u ? 7u : ((rty & 3u) < 2u ? 2u : (rty & 7u));
        const uint32_t pmask = is_cmp ? BUSTER_WF_TY_ARRAY : ~7u;
        const uint32_t bad_l = lty & ((lty & BUSTER_WF_TY_PTR_MASK) != 0u ? pmask : ~7u);
        const uint32_t bad_r = rty & ((rty & BUSTER_WF_TY_PTR_MASK) != 0u ? pmask : ~7u);
        const uint32_t r_imm32 = (uint32_t)(rty == 2u) & (uint32_t)((ro & (uint32_t)BUSTER_WF_VAL_IMM) != 0u);
        const uint32_t sz_bad = ((l_eff ^ r_eff) & 1u) & (1u - ((l_eff & 1u) & r_imm32));
        if (BUSTER_LIKELY(((opw & 0x100u) | bad_l | bad_r | sz_bad) == 0u && (ro & 0x210u) != 0x10u && ((lo & ro) & (uint32_t)BUSTER_WF_VAL_IMM) == 0u &&
                          (ro & 0x6fu) != tgt))
        {
            uint64_t* const m = b->m + b->sb[r];
            const bool in_place = is_cmp && (lo & 0x30u) == 0u;
            const uint32_t dst = in_place ? lo & 15u : tgt;
            const uint32_t tcls = (lty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (lty & 7u);
            m[0] = !in_place && (lo & 0x3fu) != tgt ? wfb_mop(wf_load_mop_lut[(((lo >> 4) & 3u) << 3) | tcls] | (tgt << 8) | ((lo & 15u) << 12), (uint32_t)(lv >> 32)) : 0u;
            const uint32_t cc = wf_cc_lut[((l_eff | r_eff) >> 2) & 1u][(op_idx - 3u) & 7u];
            const uint32_t uns_shr = (uint32_t)(op_idx == 10u && (l_eff & 4u) != 0u);
            m[1] = wfb_mop(((opw & 0xffu) - uns_shr) | ((l_eff & 1u) << 6) | (dst << 8) | ((ro & 15u) << 12), (uint32_t)(rv >> 32));
            uint32_t res = (op_idx == 9u || op_idx == 10u) ? l_eff : (l_eff | r_eff);
            if (is_cmp)
            {
                m[2] = wf_mop_pack(WF_MOP_SETCC, 2u, tgt, 0u, cc, 0u, 0);
                b->ccp[r] = b->sb[r] + 2u;
                b->cc[r] = (uint8_t)cc;
                res = 2u;
            }
            b->val[r] = (uint64_t)tgt | ((uint64_t)res << 8);
        }
        else
        {
            wfb_binop_cold(eng, b, r, tok, lv, rv, tgt);
        }
    }
}

static void wfb_k_casg(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint32_t rc = b->rec[r];
        const uint32_t a = b->at[r];
        const uint64_t lv = wfb_left(b, r - (rc >> 24), a & 7u);
        wfb_binop_cold(eng, b, r, b->kind[rc & 0xffffu], lv, b->val[r - 1u], wfb_tgt(a));
    }
}

static void wfb_unary_cold(WfEngine* eng, WfbCtx* b, uint32_t r, uint32_t uop, uint32_t cty, uint64_t v, uint32_t tgt)
{
    const WfbGuard g = wfb_guard(eng);
    eng->expr_io[0] = v;
    eng->expr_io[1] = (uint64_t)uop | ((uint64_t)tgt << 8) | ((uint64_t)cty << 16);
    b->val[r] = wf_expr_unary_io_cold(eng);
    b->cc[r] = (uint8_t)eng->expr_io[3];
    wfb_take(eng, b, r, g);
}

static void wfb_k_unary(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        wfb_unary_cold(eng, b, r, b->kind[b->rec[r] & 0xffffu], 0u, b->val[r - 1u], wfb_tgt(b->at[r]));
    }
}

static void wfb_k_addr(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint64_t v = b->val[r - 1u];
        const uint32_t tgt = wfb_tgt(b->at[r]);
        const uint32_t ty = wf_val_type(v);
        if (BUSTER_LIKELY((v & BUSTER_WF_VAL_LVAL) != 0u && ((ty & ~7u) == 0u || ((ty & BUSTER_WF_TY_STRUCT) != 0u && (ty & BUSTER_WF_TY_PTR_MASK) == 0u))))
        {
            const int32_t d = wf_val_disp(v);
            const uint32_t reg = (uint32_t)v & 15u;
            uint64_t mop = 0u;
            if (d != 0)
            {
                mop = wf_mop_pack(WF_MOP_LEA_DISP, 3u, tgt, reg, 0u, 0u, d);
            }
            else if (reg != tgt)
            {
                mop = wf_mop_pack(WF_MOP_MOV_RR, 3u, tgt, reg, 0u, 0u, 0);
            }
            b->m[b->sb[r]] = mop;
            const uint32_t pty = 3u | (wf_ty_is_bool(ty) ? 0u : BUSTER_WF_TY_UNSIGNED) | (1u << BUSTER_WF_TY_PTR_SHIFT) |
                                 ((ty & BUSTER_WF_TY_STRUCT) != 0u ? (ty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_SID_MASK))
                                                                   : (((ty & 3u) << BUSTER_WF_TY_PELEM_SHIFT) | ((ty & 4u) << 21)));
            b->val[r] = wf_val_pack((uint8_t)tgt, 0u, pty, 0);
        }
        else
        {
            wfb_unary_cold(eng, b, r, WF_TOK_AMP, 0u, v, tgt);
        }
    }
}

static void wfb_k_cast(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    const uint8_t* const kind = b->kind;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint32_t p = b->rec[r] & 0xffffu;
        uint32_t o = p - 1u;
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
                if (kind[q] == WF_TOK_STAR)
                {
                    cty = wf_ty_ptr_warm(cty);
                }
                q += 1u;
            }
            ok = q == p;
        }
        if (BUSTER_UNLIKELY(!ok))
        {
            ok = wf_parse_type_name_cold(eng, b->t0 + o + 1u, b->t0 + b->n, &cty) == b->t0 + p + 1u;
            if (!ok)
            {
                wfb_fail_at(b, r, WFB_WHY_TYPE);
            }
        }
        wfb_unary_cold(eng, b, r, 0xfeu, cty, b->val[r - 1u], wfb_tgt(b->at[r]));
    }
}

static void wfb_k_init(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint32_t rc = b->rec[r];
        const uint32_t p = rc & 0xffffu;
        const uint64_t home = b->val[r - (rc >> 24)];
        const bool for_init = b->lt[p] != 0u;
        const uint32_t ty = wf_val_type(home);
        const bool in_reg = (home & BUSTER_WF_VAL_LVAL) == 0u;
        const uint32_t dst = in_reg ? (uint32_t)home & 15u : (uint32_t)WF_REG_RAX;
        uint64_t iv = b->val[r - 1u];
        const uint32_t ity = wf_val_type(iv);
        const bool need_widen = wf_ty_size_log2(ty) == 3u && wf_ty_size_log2(ity) < 3u;
        uint32_t sr = dst;
        WfbOut o;
        o.n = 0u;
        if (for_init && need_widen && wf_val_is_imm(iv) && ((ity & BUSTER_WF_TY_UNSIGNED) == 0u || wf_val_disp(iv) >= 0) && !wf_ty_is_float(ty) &&
            !wf_ty_is_float(ity) && !wf_ty_is_bool(ty))
        {
            wfb_o(&o, WF_MOP_MOV_RI32 | (3u << 6) | (dst << 8), (uint32_t)wf_val_disp(iv));
        }
        else
        {
            if (BUSTER_UNLIKELY(wf_ty_is_float(ty) || wf_ty_is_float(ity) || wf_ty_is_ldouble(ity) || wf_ty_is_bool(ty) || wf_ty_is_i128(ity) || (for_init && need_widen) ||
                                ((ity & BUSTER_WF_TY_PTR_MASK) == 0u && (ity & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_VOID)) != 0u)))
            {
                const WfbGuard g = wfb_guard(eng);
                iv = wf_emit_cast_cold(eng, iv, ty, (uint8_t)dst);
                wfb_take_out(eng, b, r, g, &o);
            }
            const bool reg_src = (iv & (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) == 0u;
            const bool do_widen = !for_init && need_widen;
            sr = in_reg ? dst : ((!for_init && !do_widen && reg_src) ? (uint32_t)iv & 15u : (uint32_t)WF_REG_RAX);
            if (in_reg || do_widen || !reg_src || for_init)
            {
                wfb_o_widen(eng, b, r, &o, iv, sr, do_widen);
            }
        }
        if (!in_reg)
        {
            wfb_o_store(&o, wf_ty_size_log2(ty), sr, WF_REG_RBP, wf_val_disp(home));
        }
        else if ((ty & ~7u) == 0u && (ty & 3u) < 2u)
        {
            wfb_o_narrow(&o, ty, dst);
        }
        wfb_put(b, r, o.m, o.n);
        b->val[r] = home;
    }
}

static void wfb_k_return(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t r = list[i];
        const uint64_t in = b->val[r];
        const uint32_t fty = (uint32_t)in;
        const uint32_t lab = (uint32_t)(in >> 32);
        const uint64_t rv = b->val[r - 1u];
        const uint32_t rty = wf_val_type(rv);
        WfbOut o;
        o.n = 0u;
        if ((fty & (BUSTER_WF_TY_VOID | BUSTER_WF_TY_PTR_MASK)) == BUSTER_WF_TY_VOID && (rty & (BUSTER_WF_TY_VOID | BUSTER_WF_TY_PTR_MASK)) != BUSTER_WF_TY_VOID)
        {
            wfb_fail_at(b, r, WFB_WHY_TYPE);
        }
        const bool fbad = (fty & BUSTER_WF_TY_PTR_MASK) == 0u && ((fty & (BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PUNSIGNED)) != 0u ||
                                                                  (fty & (BUSTER_WF_TY_I128 | BUSTER_WF_TY_BITFIELD)) == BUSTER_WF_TY_I128);
        const bool rbad = (rty & BUSTER_WF_TY_PTR_MASK) == 0u && ((rty & (BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PUNSIGNED)) != 0u ||
                                                                  (rty & (BUSTER_WF_TY_I128 | BUSTER_WF_TY_BITFIELD)) == BUSTER_WF_TY_I128);
        if (BUSTER_UNLIKELY(fbad || rbad))
        {
            const WfbGuard g = wfb_guard(eng);
            wf_emit_return_special_cold(eng, rv, fty);
            wfb_take_out(eng, b, r, g, &o);
        }
        else
        {
            wfb_o_load(eng, b, r, &o, rv, WF_REG_RAX);
            if (wf_ty_size_log2(fty) != wf_ty_size_log2(rty) || wf_ty_size_log2(fty) < 2u)
            {
                const WfbGuard g = wfb_guard(eng);
                wf_emit_return_convert_cold(eng, fty, rty);
                wfb_take_out(eng, b, r, g, &o);
            }
        }
        if (lab != 0u)
        {
            o.m[o.n++] = WFB_JMP_MOP(lab - 1u);
        }
        wfb_put(b, r, o.m, o.n);
    }
}

static void wfb_k_none(WfEngine* eng, WfbCtx* b, const uint16_t* list, uint32_t n)
{
    BUSTER_UNUSED(eng);
    BUSTER_UNUSED(b);
    BUSTER_UNUSED(list);
    BUSTER_UNUSED(n);
}

static const WfbKernel wfb_kernels[WFB_KSTRIDE] = {
    [WFB_C_ARG - WFB_FIRST_OP] = wfb_k_arg,
    [WFB_C_MEMB - WFB_FIRST_OP] = wfb_k_memb,
    [WFB_C_INDEX - WFB_FIRST_OP] = wfb_k_index,
    [WFB_C_CALL - WFB_FIRST_OP] = wfb_k_call,
    [WFB_C_POST - WFB_FIRST_OP] = wfb_k_post,
    [WFB_C_SCPUSH - WFB_FIRST_OP] = wfb_k_scpush,
    [WFB_C_QPUSH - WFB_FIRST_OP] = wfb_k_qpush,
    [WFB_C_CPUSH - WFB_FIRST_OP] = wfb_k_cpush,
    [WFB_C_COND - WFB_FIRST_OP] = wfb_k_cond,
    [WFB_C_ASG - WFB_FIRST_OP] = wfb_k_asg,
    [WFB_C_CASG - WFB_FIRST_OP] = wfb_k_casg,
    [WFB_C_ALU - WFB_FIRST_OP] = wfb_k_alu,
    [WFB_C_CMP - WFB_FIRST_OP] = wfb_k_alu,
    [WFB_C_SHIFT - WFB_FIRST_OP] = wfb_k_alu,
    [WFB_C_DIV - WFB_FIRST_OP] = wfb_k_casg,
    [WFB_C_SCRED - WFB_FIRST_OP] = wfb_k_scred,
    [WFB_C_TRED - WFB_FIRST_OP] = wfb_k_tred,
    [WFB_C_INIT - WFB_FIRST_OP] = wfb_k_init,
    [WFB_C_NEG - WFB_FIRST_OP] = wfb_k_unary,
    [WFB_C_LNOT - WFB_FIRST_OP] = wfb_k_unary,
    [WFB_C_DEREF - WFB_FIRST_OP] = wfb_k_unary,
    [WFB_C_ADDR - WFB_FIRST_OP] = wfb_k_addr,
    [WFB_C_PRE - WFB_FIRST_OP] = wfb_k_unary,
    [WFB_C_CAST - WFB_FIRST_OP] = wfb_k_cast,
    [WFB_C_SIZEOF - WFB_FIRST_OP] = wfb_k_none,
    [WFB_C_RETURN - WFB_FIRST_OP] = wfb_k_return,
    [26] = wfb_k_none,
    [27] = wfb_k_none,
};

static void wfb_run_kernels(WfEngine* eng, WfbCtx* b)
{
    uint32_t start = 0u;
    for (uint32_t k = 0u; k < 9u * WFB_KSTRIDE; k += 1u)
    {
        const uint32_t end = b->bucket[k];
        if (end != start)
        {
#if WFB_PROF
            const uint64_t t0 = __rdtsc();
#endif
            wfb_kernels[k % WFB_KSTRIDE](eng, b, b->order + start, end - start);
#if WFB_PROF
            wfb_prof_class[k % WFB_KSTRIDE] += __rdtsc() - t0;
            wfb_prof_class_n[k % WFB_KSTRIDE] += end - start;
            wfb_prof_class_calls[k % WFB_KSTRIDE] += 1u;
#endif
        }
        start = end;
    }
    // Taller trees than the buckets hold: in postfix order.
    for (uint32_t i = start; i < b->nop; i += 1u)
    {
        const uint32_t c = (b->rec[b->order[i]] >> 16) & 255u;
        wfb_kernels[c - WFB_FIRST_OP](eng, b, b->order + i, 1u);
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// After the kernels: registers saved around calls, for steps moved to the ends of their loops, and the checks of what
// the walk and the attributes assumed.

WFB_INLINE uint32_t wfb_live_mask(const WfbCtx* b, uint32_t x)
{
    uint32_t mask = 0u;
    while (x != WFB_NO_PEND)
    {
        const uint32_t v = (uint32_t)b->val[x];
        const uint32_t reg = v & 15u;
        if ((v & (uint32_t)(BUSTER_WF_VAL_IMM | BUSTER_WF_VAL_STACK)) == 0u && reg != WF_REG_RBX && reg < WF_REG_R12)
        {
            mask |= 1u << reg;
        }
        x = b->pend[x];
    }
    return mask;
}

static void wfb_fixups(WfbCtx* b, WfbFn* f)
{
    for (uint32_t i = f->cl[0]; i < f->cl[1]; i += 1u)
    {
        const WfbCall* const cl = &b->call[i + 1u];
        const uint32_t r = b->base[cl->close];
        if (b->rec[r] == 0u || b->pend[r] == WFB_NO_PEND)
        {
            continue;
        }
        uint32_t mask = wfb_live_mask(b, b->pend[r]);
        if (mask != 0u)
        {
            uint64_t m[24];
            uint32_t n = 0u;
            const bool odd = (__builtin_popcount(mask) & 1) != 0;
            for (uint32_t x = mask; x != 0u; x &= x - 1u)
            {
                m[n++] = WF_MOP_PUSH_R | (3u << 6) | ((uint32_t)__builtin_ctz(x) << 8);
            }
            if (odd)
            {
                m[n++] = wfb_mop(WF_MOP_SUB_RI | (3u << 6) | ((uint32_t)WF_REG_RSP << 8), 8u);
            }
            wfb_put(b, b->base[(uint32_t)cl->open - 1u], m, n);
            n = 0u;
            if (odd)
            {
                m[n++] = wfb_mop(WF_MOP_ADD_RI | (3u << 6) | ((uint32_t)WF_REG_RSP << 8), 8u);
            }
            while (mask != 0u)
            {
                const uint32_t reg = 31u - (uint32_t)__builtin_clz(mask);
                mask &= ~(1u << reg);
                m[n++] = WF_MOP_POP_R | (3u << 6) | (reg << 8);
            }
            wfb_append(b, r, m, n);
        }
    }
    for (uint32_t i = f->ix[0]; i < f->ix[1]; i += 1u)
    {
        const uint32_t e = b->ixe[i];
        const uint32_t r = b->base[e];
        if (b->lt[e] != 1u && b->rec[r] != 0u)
        {
            const uint32_t live = wfb_live_mask(b, b->pend[r - 1u]);
            const uint32_t m = ((live >> 8) & 7u) | (((live >> 6) & 3u) << 3) | (((live >> 2) & 1u) << 5) | (((live >> 1) & 1u) << 6);
            const uint32_t rb = m != 0u ? 32u - (uint32_t)__builtin_clz(m) : 0u;
            if (rb != (b->at[r - 1u] & 7u))
            {
                wfb_fail(f, WFB_WHY_INDEX_FORM);
            }
        }
    }
}

// Copies the mops of slots [i, e) to out, markers expanded; returns their count.
static uint32_t wfb_gather(const WfbCtx* b, uint32_t i, uint32_t e, uint64_t* out)
{
    const uint64_t* const m = b->m;
    uint32_t n = 0u;
    const __m512i ovf = _mm512_set1_epi64((long long)WFB_OVF);
    while (i < e)
    {
        const uint32_t left = e - i;
        const __mmask8 in = left < 8u ? (__mmask8)((1u << left) - 1u) : (__mmask8)0xffu;
        const __m512i v = _mm512_maskz_loadu_epi64(in, (const void*)(m + i));
        const __mmask8 some = _mm512_test_epi64_mask(v, v);
        const __mmask8 mk = _mm512_test_epi64_mask(v, ovf);
        if (BUSTER_LIKELY(mk == 0u))
        {
            _mm512_storeu_si512((void*)(out + n), _mm512_maskz_compress_epi64(some, v));
            n += (uint32_t)__builtin_popcount(some);
            i += 8u;
        }
        else
        {
            const uint32_t k = (uint32_t)__builtin_ctz((uint32_t)mk);
            const __mmask8 head = (__mmask8)(some & ((1u << k) - 1u));
            _mm512_storeu_si512((void*)(out + n), _mm512_maskz_compress_epi64(head, v));
            n += (uint32_t)__builtin_popcount(head);
            const uint64_t x = m[i + k];
            if ((x & WFB_OVF_STEP) != 0u)
            {
                const WfbStep* const st = &b->step[(uint32_t)x & 0xffffffu];
                memcpy(out + n, m + WFB_MAX_SLOT + st->start, (size_t)st->n * sizeof(uint64_t));
                n += st->n;
            }
            else
            {
                const uint32_t start = WFB_MAX_SLOT + (uint32_t)(x >> 32);
                n += wfb_gather(b, start, start + ((uint32_t)x & 0xffffffu), out + n);
            }
            i += k + 1u;
        }
    }
    return n;
}

static void wfb_steps(WfbCtx* b, uint32_t s0)
{
    for (uint32_t i = s0; i < b->nstep; i += 1u)
    {
        WfbStep* const st = &b->step[i];
        const uint32_t a = b->sb[st->r0];
        const uint32_t e = b->sb[st->r1];
        st->start = b->narena;
        st->n = wfb_gather(b, a, e, b->m + WFB_MAX_SLOT + b->narena);
        b->narena += st->n;
        memset(b->m + a, 0, (size_t)(e - a) * sizeof(uint64_t));
    }
}

// Writes one function to the ring: prologue, parameters, body, epilogue, as wf_lower_function lays them out.
static void wfb_commit(WfEngine* eng, WfbCtx* b, const WfbFn* f, bool is_main)
{
    const uint32_t uc = f->used_callee;
    const uint32_t s0 = b->sb[f->r0];
    const uint32_t s1 = b->sb[f->r1];
    if (eng->mop_count + 1024u + 2u * (s1 - s0) + b->narena >= BUSTER_WF_MOP_RING_CAP && eng->mop_count != 0u)
    {
        wf_flush_mops_cold(eng);
    }
    const uint32_t align_pad = (uc & 1u) != 0u ? 8u : 0u;
    const uint32_t initial_stack = 256u + align_pad;
    const uint32_t mc0 = eng->mop_count;
    memcpy(eng->mops + mc0, wf_prolog_mops[uc], 9u * sizeof(uint64_t));
    eng->mops[mc0] |= (uint64_t)f->start_lbl << 32;
    const uint32_t sub = mc0 + 3u + uc;
    uint32_t mc = sub + 1u;
    memcpy(eng->mops + mc, b->m + WFB_MAX_SLOT + f->pm0, (size_t)f->pmn * sizeof(uint64_t));
    mc += f->pmn;
    mc += wfb_gather(b, s0, s1, eng->mops + mc);
    const uint32_t total_below = (((uint32_t)(-f->next_slot)) + 15u) & ~15u;
    const uint32_t fn_mops = mc - mc0;
    const uint32_t raw = f->peak_callee <= uc ? f->peak_callee : uc;
    const uint32_t assigned = fn_mops < BUSTER_WF_PROLOG_TRIM_MAX_MOPS ? raw : uc;
    const uint32_t init_end = initial_stack + uc * 8u;
    const uint32_t frame_end = total_below > init_end ? total_below : init_end;
    eng->mops[sub] = wf_prolog_mops[0][3] | ((uint64_t)(frame_end - assigned * 8u) << 32);
    for (uint32_t i = assigned; i < uc; i += 1u)
    {
        eng->mops[mc0 + 3u + i] = 0u;
    }
    if (is_main)
    {
        eng->mops[mc++] = wf_mop_pack(WF_MOP_XOR_RR, 2u, WF_REG_RAX, WF_REG_RAX, 0u, 0u, 0);
    }
    memcpy(eng->mops + mc, wf_epilog_mops[assigned], 8u * sizeof(uint64_t));
    eng->mops[mc] |= (uint64_t)f->epi_lbl << 32;
    eng->mops[mc + 2u + assigned] |= (uint64_t)f->end_lbl << 32;
    eng->mop_count = mc + 3u + assigned;
    WFB_TICK(WFB_T_COMMIT);
}

// ---------------------------------------------------------------------------------------------------------------------
// Driver.

static uint32_t wfb_mode = 0xffu; // 0 off, 1 on, 2 compare every function with the scalar path
static uint32_t wfb_batch_tok = 8192u;
static uint32_t wfb_stat_fn[WFB_WHY_COUNT];
static uint64_t wfb_stat_tok[WFB_WHY_COUNT];
static uint32_t wfb_stat_diff;
static bool wfb_want_report;
// Research switches: which functions the batch path took (written), and a set both paths are limited to (read), so that
// the two can be timed on the same functions.
static uint8_t wfb_set[1u << 20];
static bool wfb_set_in;
static FILE* wfb_set_out;
static uint32_t wfb_set_at;
static uint32_t wfb_set_n;

static void wfb_report(void);

static void wfb_init(void)
{
    const char* const m = getenv("BUSTER_WF_BATCH");
    const char* const t = getenv("BUSTER_WF_BATCH_TOK");
    wfb_mode = m != NULL ? (uint32_t)atoi(m) : 0u;
    wfb_batch_tok = t != NULL ? (uint32_t)atoi(t) : wfb_batch_tok;
    wfb_batch_tok = wfb_batch_tok > WFB_MAX_TOK ? WFB_MAX_TOK : (wfb_batch_tok & ~63u);
    const char* const si = getenv("BUSTER_WF_SET");
    const char* const so = getenv("BUSTER_WF_SET_OUT");
    if (si != NULL)
    {
        FILE* const fi = fopen(si, "r");
        wfb_set_n = fi != NULL ? (uint32_t)fread(wfb_set, 1u, sizeof(wfb_set), fi) : 0u;
        wfb_set_in = wfb_set_n != 0u;
        if (fi != NULL)
        {
            fclose(fi);
        }
    }
    wfb_set_out = so != NULL ? fopen(so, "w") : NULL;
    if (wfb_mode != 0u)
    {
        const size_t huge = (size_t)2u << 20;
        const size_t size = (sizeof(WfbCtx) + huge - 1u) & ~(huge - 1u);
        uint8_t* const raw = mmap(NULL, size + huge, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (raw == MAP_FAILED)
        {
            wfb_mode = 0u;
        }
        else
        {
            uint8_t* const at = (uint8_t*)(((uintptr_t)raw + huge - 1u) & ~(uintptr_t)(huge - 1u));
            (void)madvise(at, size, MADV_HUGEPAGE);
            wfb_g = (WfbCtx*)(void*)at;
            wfb_want_report = wfb_mode == 2u || getenv("BUSTER_WF_BATCH_REPORT") != NULL;
        }
    }
}

static uint32_t wfb_list_at(const WfbCtx* b, const uint16_t* list, uint32_t k, uint32_t p)
{
    uint32_t i = b->wc[p >> 6][k];
    while (list[i] < p)
    {
        i += 1u;
    }
    return i;
}

static void wfb_ranges(WfbCtx* b, WfbFn* f)
{
    for (uint32_t end = 0u; end < 2u; end += 1u)
    {
        const uint32_t p = end != 0u ? f->e + 1u : f->s;
        f->rd[end] = wfb_list_at(b, b->rd, WFB_L_RD, p);
        f->lf[end] = wfb_list_at(b, b->lf, WFB_L_LF, p);
        f->ct[end] = wfb_list_at(b, b->ct, WFB_L_CT, p);
        f->cl[end] = wfb_list_at(b, b->cal, WFB_L_CAL, p);
        f->cm[end] = wfb_list_at(b, b->cma, WFB_L_CMA, p);
        f->ix[end] = wfb_list_at(b, b->ixo, WFB_L_IXO, p);
        f->st[end] = wfb_list_at(b, b->szt, WFB_L_SZT, p);
        f->se[end] = wfb_list_at(b, b->sze, WFB_L_SZE, p);
        f->ds[end] = wfb_list_at(b, b->dst, WFB_L_DST, p);
        f->co[end] = wfb_list_at(b, b->cto, WFB_L_CTO, p);
        f->qu[end] = wfb_list_at(b, b->quo, WFB_L_QUO, p);
    }
    f->goto_pos = UINT32_MAX;
    for (uint32_t i = f->ct[0]; i < f->ct[1]; i += 1u)
    {
        const uint32_t k = b->kind[b->ct[i]];
        if (k == WF_TOK_KW_GOTO || k == WF_TOK_COLON)
        {
            f->goto_pos = b->ct[i];
            break;
        }
    }
}

static void wfb_scalar(WfEngine* eng, const WfFnJob* job)
{
    eng->cur_param_ids = eng->qfn_pids + job->p_off;
    eng->cur_param_types = eng->qfn_ptys + job->p_off;
    eng->cur_param_kr_float_mask = job->kr_float_mask;
    eng->fn_is_variadic = (job->is_variadic != 0u);
    eng->decl_is_weak = (job->is_weak != 0u);
    WFB_TICK(WFB_T_OTHER);
    wf_lower_function(eng, job->name_id, job->ret_ty, job->fn_flags, job->body_start, job->body_end);
    WFB_TICK(WFB_T_SCALAR);
}

// Masks: functions with a kind this file does not model never enter the parse.
static void wfb_live(WfbCtx* b, const uint8_t* tk, uint32_t nfn)
{
    const uint32_t words = b->n >> 6;
    const __m512i d0 = wfb_ld(wfb_td);
    const __m512i d1 = wfb_ld(wfb_td + 64);
    memset(b->live, 0, ((size_t)words + 2u) * sizeof(uint64_t));
    for (uint32_t i = 0u; i < nfn; i += 1u)
    {
        WfbFn* const f = &b->fn[i];
        const uint32_t w0 = f->s >> 6;
        const uint32_t w1 = f->e >> 6;
        uint64_t rare = 0u;
        for (uint32_t w = w0; w <= w1; w += 1u)
        {
            uint64_t in = ~UINT64_C(0);
            in = w == w0 ? in << (f->s & 63u) : in;
            in = w == w1 ? in & (~UINT64_C(0) >> (63u - (f->e & 63u))) : in;
            const __m512i k = _mm512_loadu_si512((const void*)(tk + ((size_t)w << 6)));
            const __m512i x = _mm512_permutex2var_epi8(d0, k, d1);
            rare |= in & ((uint64_t)_mm512_test_epi8_mask(x, _mm512_set1_epi8(1 << 1)) | (uint64_t)_mm512_movepi8_mask(k));
        }
        if (rare != 0u)
        {
            wfb_fail(f, WFB_WHY_TOKEN);
        }
        else
        {
            for (uint32_t w = w0; w <= w1; w += 1u)
            {
                uint64_t in = ~UINT64_C(0);
                in = w == w0 ? in << (f->s & 63u) : in;
                in = w == w1 ? in & (~UINT64_C(0) >> (63u - (f->e & 63u))) : in;
                b->live[w] |= in;
            }
        }
    }
}

static void wfb_parse(WfEngine* eng, WfbCtx* b, uint32_t nfn)
{
    const WfTile* const tile = eng->tile;
    b->data = tile->data + b->t0;
    b->bdep = tile->brace_depth + b->t0;
    b->pdep = tile->paren_depth + b->t0;
    b->nfn = nfn;
    b->narena = 0u;
    b->nstep = 0u;
    b->ngl = 0u;
    WFB_TICK(WFB_T_OTHER);
    wfb_live(b, tile->kind + b->t0, nfn);
    WFB_TICK(WFB_T_LIVE);
    wfb_planes(b, tile->kind + b->t0);
    WFB_TICK(WFB_T_PLANES);
    wfb_typedefs(b, eng->binds);
    WFB_TICK(WFB_T_TYPEDEFS);
    wfb_grammar(b);
    WFB_TICK(WFB_T_GRAMMAR);
    wfb_extents(b);
    WFB_TICK(WFB_T_EXTENTS);
    wfb_calls(b);
    WFB_TICK(WFB_T_CALLS);
    wfb_ranks(b);
    WFB_TICK(WFB_T_RANKS);
    memset(b->m, 0, ((size_t)b->nslots + 8u) * sizeof(uint64_t));
    WFB_TICK(WFB_T_ZERO);
    for (uint32_t i = 0u; i < nfn; i += 1u)
    {
        WfbFn* const f = &b->fn[i];
        f->r0 = b->base[f->s];
        f->r1 = b->base[f->e] + 1u;
        if (f->bad == 0u)
        {
            const uint32_t w0 = f->s >> 6;
            const uint32_t w1 = f->e >> 6;
            uint64_t bad = 0u;
            for (uint32_t w = w0; w <= w1; w += 1u)
            {
                uint64_t in = ~UINT64_C(0);
                in = w == w0 ? in << (f->s & 63u) : in;
                in = w == w1 ? in & (~UINT64_C(0) >> (63u - (f->e & 63u))) : in;
                bad |= b->badw[w] & in;
            }
            if (bad != 0u || b->depth[f->s] != 0u || b->depth[f->e] != 0u)
            {
                wfb_fail(f, WFB_WHY_TOKEN);
            }
        }
    }
}

// Walk, control flow and attributes of one function; false when it goes to the scalar path.
static bool wfb_front(WfEngine* eng, WfbCtx* b, WfbFn* f, const WfFnJob* job)
{
    const uint32_t ngl0 = b->ngl;
    const uint32_t nstep0 = b->nstep;
    const uint32_t rodata0 = eng->rodata_used;
    eng->cur_param_ids = eng->qfn_pids + job->p_off;
    eng->cur_param_types = eng->qfn_ptys + job->p_off;
    eng->cur_param_kr_float_mask = job->kr_float_mask;
    eng->fn_is_variadic = (job->is_variadic != 0u);
    eng->decl_is_weak = (job->is_weak != 0u);
    WFB_TICK(WFB_T_OTHER);
    wfb_ranges(b, f);
    wfb_walk(eng, b, f, job);
    f->end_lbl = eng->label_count++;
    WFB_TICK(WFB_T_WALK);
    if (f->bad == 0u)
    {
        wfb_control(eng, b, f);
    }
    WFB_TICK(WFB_T_CONTROL);
    if (f->bad == 0u)
    {
        wfb_links(eng, b, f);
    }
    WFB_TICK(WFB_T_LINKS);
    if (f->bad == 0u)
    {
        wfb_attrs(b, f);
    }
    WFB_TICK(WFB_T_ATTRS);
    if (f->bad != 0u)
    {
        b->ngl = ngl0;
        b->nstep = nstep0;
        eng->rodata_used = rodata0;
    }
    return f->bad == 0u;
}

static void wfb_kernels_of(WfEngine* eng, WfbCtx* b, uint32_t i0, uint32_t i1, uint32_t gl0, uint32_t st0)
{
    WFB_TICK(WFB_T_OTHER);
    wfb_heights(b, b->fn[i0].r0, b->fn[i1 - 1u].r1);
    if (b->fars != 0u)
    {
        wfb_heights_far(b);
    }
    WFB_TICK(WFB_T_HEIGHTS);
    wfb_sort(b);
    WFB_TICK(WFB_T_SORT);
    wfb_k_leaf(eng, b, b->gl + gl0, b->ngl - gl0);
    WFB_TICK(WFB_T_LEAF);
    wfb_run_kernels(eng, b);
    WFB_TICK(WFB_T_KERNELS);
#if WFB_PROF
    wfb_prof_groups += 1u;
#endif
    for (uint32_t i = i0; i < i1; i += 1u)
    {
        WfbFn* const f = &b->fn[i];
        if (f->bad == 0u)
        {
            wfb_fixups(b, f);
        }
    }
    wfb_steps(b, st0);
    WFB_TICK(WFB_T_FIXUPS);
}

static void wfb_count(const WfbFn* f)
{
    const uint32_t why = f->bad != 0u ? f->why : 0u;
    if (wfb_set_out != NULL)
    {
        fputc(why == 0u ? '1' : '0', wfb_set_out);
        fflush(wfb_set_out);
    }
    wfb_stat_fn[why] += 1u;
    wfb_stat_tok[why] += f->e - f->s;
}

// Lowers the pending functions [i0, i1) of the batch.
static void wfb_finish_group(WfEngine* eng, WfbCtx* b, const WfFnJob* jobs, uint32_t i0, uint32_t i1, uint32_t gl0, uint32_t st0)
{
    if (i0 != i1)
    {
        wfb_kernels_of(eng, b, i0, i1, gl0, st0);
        const uint32_t rodata1 = eng->rodata_used;
        for (uint32_t i = i0; i < i1; i += 1u)
        {
            const WfbFn* const f = &b->fn[i];
            if (f->job == UINT32_MAX)
            {
                continue;
            }
            wfb_count(f);
            if (BUSTER_LIKELY(f->bad == 0u))
            {
                wfb_commit(eng, b, f, jobs[f->job].name_id == eng->main_ident_id);
            }
            else
            {
                // Its strings and symbols are placed already: the scalar path finds them where it would have put them.
                eng->rodata_used = f->rodata0;
                wfb_scalar(eng, &jobs[f->job]);
                eng->rodata_used = rodata1;
            }
        }
    }
}

static const char* wfb_op_name(uint32_t op)
{
    static char buf[16];
    snprintf(buf, sizeof(buf), "op%u", op);
    return buf;
}

static void wfb_print_mop(const char* tag, uint64_t m)
{
    const uint32_t lo = (uint32_t)m;
    fprintf(stderr, "    %s %-6s sz%u d%-2u s%-2u aux%-2u fl%x imm %d\n", tag, wfb_op_name(lo & 63u), (lo >> 6) & 3u, (lo >> 8) & 15u, (lo >> 12) & 15u, (lo >> 16) & 15u,
            (lo >> 20) & 15u, (int32_t)(m >> 32));
}

static void wfb_dump(const WfEngine* eng, const WfbCtx* b, const WfbFn* f)
{
    fprintf(stderr, "ranks %u..%u slots %u..%u arena %u steps %u bad %u %s\n", f->r0, f->r1, b->sb[f->r0], b->sb[f->r1], b->narena, b->nstep, f->bad, wfb_why_names[f->why]);
    for (uint32_t i = 0u; i < b->nstep; i += 1u)
    {
        fprintf(stderr, "  step %u ranks %u..%u arena %u+%u\n", i, b->step[i].r0, b->step[i].r1, b->step[i].start, b->step[i].n);
    }
    for (uint32_t r = f->r0; r < f->r1; r += 1u)
    {
        const uint32_t rc = b->rec[r];
        const uint32_t p = rc & 0xffffu;
        const uint32_t k = b->kind[p];
        const uint32_t id = b->data[p];
        fprintf(stderr, "  r%-5u t%-5u class %-2u dist %-3u h%-2u at %02x cc %u val %016llx kind %u %.*s\n", r, p, (rc >> 16) & 255u, rc >> 24, b->nh[r], b->at[r], b->cc[r],
                (unsigned long long)b->val[r], k, k == WF_TOK_IDENT ? (int)eng->ident_str_len[id] : 0, k == WF_TOK_IDENT ? (const char*)wf_ident_ptr(eng, id) : "");
        for (uint32_t i = b->sb[r]; i < b->sb[r + 1u]; i += 1u)
        {
            if (b->m[i] != 0u)
            {
                if ((b->m[i] & WFB_OVF) != 0u)
                {
                    fprintf(stderr, "    %u: run %llx\n", i, (unsigned long long)b->m[i]);
                }
                else
                {
                    wfb_print_mop("", b->m[i]);
                }
            }
        }
    }
}

// Both paths on one function; the scalar path's mops are the ones kept.
static void wfb_shadow(WfEngine* eng, WfbCtx* b, WfbFn* f, const WfFnJob* job)
{
    static uint64_t* mine;
    static uint32_t* map;
    if (mine == NULL)
    {
        mine = malloc((size_t)BUSTER_WF_MOP_RING_CAP * 2u * sizeof(uint64_t));
        map = malloc((size_t)BUSTER_WF_MAX_LABELS * 2u * sizeof(uint32_t));
    }
    if (eng->mop_count != 0u)
    {
        wf_flush_mops_cold(eng);
    }
    if (eng->label_count + 8192u >= BUSTER_WF_MAX_LABELS)
    {
        wf_flush_and_patch_tile(eng);
    }
    const uint32_t rodata0 = eng->rodata_used;
    uint32_t n = 0u;
    b->narena = 0u;
    b->nstep = 0u;
    b->ngl = 0u;
    if (f->bad == 0u && wfb_front(eng, b, f, job))
    {
        const uint32_t i = (uint32_t)(f - b->fn);
        wfb_kernels_of(eng, b, i, i + 1u, 0u, 0u);
        const char* const dn = getenv("BUSTER_WF_BATCH_DUMP");
        if (dn != NULL && strlen(dn) == eng->ident_str_len[job->name_id] && memcmp(dn, wf_ident_ptr(eng, job->name_id), strlen(dn)) == 0)
        {
            wfb_dump(eng, b, f);
        }
        if (f->bad == 0u)
        {
            wfb_commit(eng, b, f, job->name_id == eng->main_ident_id);
            n = eng->mop_count;
            memcpy(mine, eng->mops, (size_t)n * sizeof(uint64_t));
        }
        eng->mop_count = 0u;
    }
    wfb_count(f);
    const uint32_t rodata1 = eng->rodata_used;
    eng->rodata_used = rodata0;
    const uint32_t gen = eng->flush_gen;
    wfb_scalar(eng, job);
    if (f->bad == 0u && eng->flush_gen == gen)
    {
        const uint32_t sn = eng->mop_count;
        memset(map, 0, (size_t)BUSTER_WF_MAX_LABELS * 2u * sizeof(uint32_t));
        uint32_t i = 0u;
        bool same = sn == n && rodata1 == eng->rodata_used;
        uint32_t x = 0u;
        for (uint32_t y = 0u; y < sn; y += 1u)
        {
            const uint64_t want = eng->mops[y];
            if (want == 0u)
            {
                continue;
            }
            while (x < n && mine[x] == 0u)
            {
                x += 1u;
            }
            const uint64_t got = x < n ? mine[x] : 0u;
            const bool lbl = (((uint32_t)want >> 20) & (BUSTER_WF_MOP_FLAG_LABEL | BUSTER_WF_MOP_FLAG_BRANCH)) != 0u;
            bool eq = lbl ? (uint32_t)want == (uint32_t)got : want == got;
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
                i = y;
                break;
            }
            i = y + 1u;
            x += 1u;
        }
        same = i == sn && rodata1 == eng->rodata_used;
        if (!same)
        {
            wfb_stat_diff += 1u;
            const uint32_t idlen = eng->ident_str_len[job->name_id];
            fprintf(stderr, "DIFF %.*s tokens %u: mop %u of %u (mine %u) rodata %u %u\n", (int)idlen, (const char*)wf_ident_ptr(eng, job->name_id), f->e - f->s, i, sn, n,
                    rodata1, eng->rodata_used);
            const uint32_t from = i > 6u ? i - 6u : 0u;
            for (uint32_t y = from; y < i + 6u && y < sn; y += 1u)
            {
                wfb_print_mop(y == i ? "want>" : "want ", eng->mops[y]);
            }
            for (uint32_t y = x > 6u ? x - 6u : 0u; y < x + 6u && y < n; y += 1u)
            {
                wfb_print_mop(y == x ? "mine>" : "mine ", mine[y]);
            }
        }
    }
}

static void wfb_report(void)
{
    uint32_t nf = 0u;
    uint64_t nt = 0u;
    for (uint32_t i = 0u; i < WFB_WHY_COUNT; i += 1u)
    {
        nf += wfb_stat_fn[i];
        nt += wfb_stat_tok[i];
    }
    for (uint32_t i = 0u; i < WFB_WHY_COUNT; i += 1u)
    {
        if (wfb_stat_fn[i] != 0u)
        {
            fprintf(stderr, "batch %-11s %6u functions %9llu tokens %5.1f%%\n", wfb_why_names[i], wfb_stat_fn[i], (unsigned long long)wfb_stat_tok[i],
                    100.0 * (double)wfb_stat_tok[i] / (double)(nt != 0u ? nt : 1u));
        }
    }
    fprintf(stderr, "batch differences %u of %u functions\n", wfb_stat_diff, nf);
#if WFB_PROF
    for (uint32_t i = 0u; i < WFB_T_COUNT; i += 1u)
    {
        fprintf(stderr, "prof %-9s %9.3f Mtsc\n", wfb_prof_names[i], (double)wfb_prof_sum[i] * 1e-6);
    }
    for (uint32_t i = 0u; i < WFB_KSTRIDE; i += 1u)
    {
        if (wfb_prof_class_n[i] != 0u)
        {
            fprintf(stderr, "prof class %-2u n %7llu calls %6llu tsc/node %6.1f\n", i + WFB_FIRST_OP, (unsigned long long)wfb_prof_class_n[i], (unsigned long long)wfb_prof_class_calls[i],
                    (double)wfb_prof_class[i] / (double)wfb_prof_class_n[i]);
        }
    }
    fprintf(stderr, "prof groups %llu parsed %llu\n", (unsigned long long)wfb_prof_groups, (unsigned long long)wfb_prof_parsed);
#endif
}

// Lowers the queued functions; called in place of wf_flush_queued_fns's loop.
static void wfb_flush_queue(WfEngine* eng, uint32_t n, bool lazy)
{
    const WfFnJob* const jobs = eng->qfn;
    WfbCtx* const b = wfb_g;
    uint32_t i = 0u;
#if WFB_PROF
    wfb_prof_last = __rdtsc();
#endif
    while (i < n)
    {
        const uint32_t t0 = jobs[i].body_start & ~63u;
        uint32_t j = i;
        while (j < n && j - i < 256u && jobs[j].body_end + 65u - t0 <= wfb_batch_tok)
        {
            b->fn[j - i] = (WfbFn){ .job = j, .s = jobs[j].body_start - t0, .e = jobs[j].body_end - t0 };
            j += 1u;
        }
        const uint32_t cnt = j - i;
        if (cnt != 0u)
        {
            b->t0 = t0;
            b->n = (b->fn[cnt - 1u].e + 1u + 63u) & ~63u;
            wfb_parse(eng, b, cnt);
#if WFB_PROF
            wfb_prof_parsed += b->n;
#endif
        }
        // Room for the batch's labels, patches and symbols.
        if (cnt != 0u && (eng->label_count + 3u * b->nct + b->nrd + 2u * b->nquo + 4u * cnt + 2048u >= BUSTER_WF_MAX_LABELS ||
                          eng->patch_count + 4u * b->nn + 1024u >= BUSTER_WF_MAX_PATCHES || eng->fn_fixup_count + 2u * cnt >= BUSTER_WF_MAX_FN_FIXUPS))
        {
            wf_flush_and_patch_tile(eng);
        }
        uint32_t pending = 0u; // first function of the open group
        uint32_t gl0 = 0u;
        uint32_t st0 = 0u;
        uint32_t k = 0u;
        for (; k < cnt; k += 1u)
        {
            WfbFn* const f = &b->fn[k];
            const WfFnJob* const job = &jobs[i + k];
            if (BUSTER_UNLIKELY(lazy))
            {
                eng->decl_keep_fn = false;
                if ((job->fn_flags & 1u) != 0u && job->keep == 0u && eng->ident_sym_idx[job->name_id] == 0u &&
                    wf_defer_static_inline_store_cold(eng, job->name_id, job->ret_ty, job->fn_flags, eng->qfn_pids + job->p_off, eng->qfn_ptys + job->p_off, job->nparams,
                                                      job->is_variadic != 0u, job->body_start, job->body_end, 0u))
                {
                    if (f->bad == 0u)
                    {
                        const uint32_t r0 = b->base[f->s];
                        memset(b->rec + r0, 0, (size_t)(b->base[f->e] + 1u - r0) * sizeof(uint32_t));
                    }
                    f->bad = 1u;
                    f->job = UINT32_MAX;
                    continue;
                }
            }
            if (wfb_mode == 2u)
            {
                wfb_shadow(eng, b, f, job);
                continue;
            }
            if (b->ngl == gl0 && pending == k && eng->mop_count > 2048u)
            {
                wf_flush_mops_cold(eng); // room for what the scalar path's helpers emit
            }
            const bool desync = f->bad != 0u && b->live[f->s >> 6] != 0u && ((b->live[f->s >> 6] >> (f->s & 63u)) & 1u) != 0u && b->depth[f->e] != b->depth[f->s];
            if (f->bad == 0u && wfb_front(eng, b, f, job))
            {
                wf_finish_func_sym_cold(eng, job->name_id, job->ret_ty, (job->fn_flags & 1u) != 0u, f->start_lbl, f->end_lbl);
                WFB_TICK(WFB_T_SYM);
            }
            else
            {
                wfb_finish_group(eng, b, jobs, pending, k, gl0, st0);
                wfb_count(f);
                wfb_scalar(eng, job);
                pending = k + 1u;
                gl0 = b->ngl;
                st0 = b->nstep;
                if (desync)
                {
                    k += 1u;
                    break;
                }
            }
        }
        if (cnt != 0u)
        {
            if (wfb_mode != 2u)
            {
                wfb_finish_group(eng, b, jobs, pending, k, gl0, st0);
            }
            i += k;
        }
        else
        {
            const WfFnJob* const job = &jobs[i];
            bool deferred = false;
            if (BUSTER_UNLIKELY(lazy))
            {
                eng->decl_keep_fn = false;
                deferred = (job->fn_flags & 1u) != 0u && job->keep == 0u && eng->ident_sym_idx[job->name_id] == 0u &&
                           wf_defer_static_inline_store_cold(eng, job->name_id, job->ret_ty, job->fn_flags, eng->qfn_pids + job->p_off, eng->qfn_ptys + job->p_off,
                                                             job->nparams, job->is_variadic != 0u, job->body_start, job->body_end, 0u);
            }
            if (!deferred)
            {
                WfbFn big = { .s = 0u, .e = job->body_end - job->body_start, .bad = 1u, .why = WFB_WHY_SIZE };
                wfb_count(&big);
                wfb_scalar(eng, job);
            }
            i += 1u;
        }
    }
}

// Drops the queued functions outside the set; returns how many are left.
static uint32_t wfb_filter(WfEngine* eng, uint32_t n)
{
    uint32_t k = 0u;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint8_t c = wfb_set[wfb_set_at];
        wfb_set_at = wfb_set_at + 1u == wfb_set_n ? 0u : wfb_set_at + 1u; // one round for each compilation of the unit
        if (c == '1')
        {
            eng->qfn[k++] = eng->qfn[i];
        }
    }
    return k;
}
