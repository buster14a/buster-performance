#define BUSTER_WF_OP_FIDX(tok) \
    (((tok) >= WF_TOK_BITOR && (tok) <= WF_TOK_STAR) ? (uint32_t)((tok) - WF_TOK_BITOR) : UINT32_C(15))
#define BUSTER_WF_OPL(tok, prec) \
    (((uint32_t)(prec) << 16) | ((uint32_t)(tok) << 9) | BUSTER_WF_OP_FIDX(tok))
#define BUSTER_WF_OPR(tok, prec) \
    (((uint32_t)(prec) << 16) | UINT32_C(0x8000) | ((uint32_t)(tok) << 9) | BUSTER_WF_OP_FIDX(tok))

static const uint32_t wf_op_lut32[256] __attribute__((aligned(64))) = {
    [WF_TOK_ASSIGN]     = BUSTER_WF_OPR(WF_TOK_ASSIGN, 2u),
    [WF_TOK_ADD_ASSIGN] = BUSTER_WF_OPR(WF_TOK_ADD_ASSIGN, 2u),
    [WF_TOK_SUB_ASSIGN] = BUSTER_WF_OPR(WF_TOK_SUB_ASSIGN, 2u),
    [WF_TOK_MUL_ASSIGN] = BUSTER_WF_OPR(WF_TOK_MUL_ASSIGN, 2u),
    [WF_TOK_DIV_ASSIGN] = BUSTER_WF_OPR(WF_TOK_DIV_ASSIGN, 2u),
    [WF_TOK_MOD_ASSIGN] = BUSTER_WF_OPR(WF_TOK_MOD_ASSIGN, 2u),
    [WF_TOK_AND_ASSIGN] = BUSTER_WF_OPR(WF_TOK_AND_ASSIGN, 2u),
    [WF_TOK_OR_ASSIGN]  = BUSTER_WF_OPR(WF_TOK_OR_ASSIGN, 2u),
    [WF_TOK_XOR_ASSIGN] = BUSTER_WF_OPR(WF_TOK_XOR_ASSIGN, 2u),
    [WF_TOK_SHL_ASSIGN] = BUSTER_WF_OPR(WF_TOK_SHL_ASSIGN, 2u),
    [WF_TOK_SHR_ASSIGN] = BUSTER_WF_OPR(WF_TOK_SHR_ASSIGN, 2u),
    [WF_TOK_LOR]        = (4u << 16) | UINT32_C(0x8000) | ((uint32_t)WF_TOK_LOR << 9) | 0x82u,
    [WF_TOK_LAND]       = (5u << 16) | UINT32_C(0x8000) | ((uint32_t)WF_TOK_LAND << 9) | 0x81u,
    [WF_TOK_QUESTION]   = (3u << 16) | 0x8083u,
    [WF_TOK_COLON]      = 0x100084u,
    [WF_TOK_COMMA]      = 0x110085u,
    [WF_TOK_DOT]        = 0x1f0000u,
    [WF_TOK_ARROW]      = 0x1f0000u,
    [WF_TOK_LBRACKET]   = 0x1f0000u,
    [WF_TOK_LPAREN]     = 0x1f0000u,
    [WF_TOK_INC]        = 0x1f0000u,
    [WF_TOK_DEC]        = 0x1f0000u,
    [WF_TOK_BITOR]      = BUSTER_WF_OPL(WF_TOK_BITOR, 6u),
    [WF_TOK_BITXOR]     = BUSTER_WF_OPL(WF_TOK_BITXOR, 7u),
    [WF_TOK_AMP]        = BUSTER_WF_OPL(WF_TOK_AMP, 8u),
    [WF_TOK_EQ]         = BUSTER_WF_OPL(WF_TOK_EQ, 9u),
    [WF_TOK_NE]         = BUSTER_WF_OPL(WF_TOK_NE, 9u),
    [WF_TOK_LT]         = BUSTER_WF_OPL(WF_TOK_LT, 10u),
    [WF_TOK_LE]         = BUSTER_WF_OPL(WF_TOK_LE, 10u),
    [WF_TOK_GT]         = BUSTER_WF_OPL(WF_TOK_GT, 10u),
    [WF_TOK_GE]         = BUSTER_WF_OPL(WF_TOK_GE, 10u),
    [WF_TOK_SHL]        = BUSTER_WF_OPL(WF_TOK_SHL, 11u),
    [WF_TOK_SHR]        = BUSTER_WF_OPL(WF_TOK_SHR, 11u),
    [WF_TOK_PLUS]       = BUSTER_WF_OPL(WF_TOK_PLUS, 12u),
    [WF_TOK_MINUS]      = BUSTER_WF_OPL(WF_TOK_MINUS, 12u),
    [WF_TOK_STAR]       = BUSTER_WF_OPL(WF_TOK_STAR, 13u),
    [WF_TOK_SLASH]      = BUSTER_WF_OPL(WF_TOK_SLASH, 13u),
    [WF_TOK_PERCENT]    = BUSTER_WF_OPL(WF_TOK_PERCENT, 13u),
};
#undef BUSTER_WF_OP_FIDX
#undef BUSTER_WF_OPL
#undef BUSTER_WF_OPR
