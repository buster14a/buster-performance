// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See Buster's licensing terms.
// Frozen lexical tables from 1c4e6c05de, edge1 and edge2. Check both C and C++.
#include <stdio.h>
#include <stdint.h>
#include <immintrin.h>
#include <buster/compiler/engine.h>

#define BUSTER_WF_CLS_STR 0x81u
#define BUSTER_WF_CLS_CHAR 0x82u
#define BUSTER_WF_CLS_HASH 0x83u
#define BUSTER_WF_CLS_BSLASH 0x84u
#define BUSTER_WF_CLS_RARE 0x85u
#define BUSTER_WF_CLS_SLASH 0x86u

#define BUSTER_WF_CLS_DUP 0x40u
#if BUSTER_WF_CXX
// `<:` in C++, until the bytes behind it say whether it is a digraph ([lex.pptoken]/3.2). No token's kind.
#define BUSTER_WF_CLS_LT_COLON 13u
#endif

static const uint8_t pin_ascii_lut_lo[64] __attribute__((aligned(64))) = {
    // Control bytes: NUL (which the source pad is), tab, LF, VT, FF and CR are white space, the rest stray (#5914).
    0, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, 0, 0, 0,
    0, 0, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    0, WF_TOK_LNOT, BUSTER_WF_CLS_STR, BUSTER_WF_CLS_HASH,
    WF_TOK_IDENT, BUSTER_WF_CLS_RARE, WF_TOK_AMP, BUSTER_WF_CLS_CHAR,
    WF_TOK_LPAREN, WF_TOK_RPAREN, WF_TOK_STAR, WF_TOK_PLUS | BUSTER_WF_CLS_DUP,
    WF_TOK_COMMA, WF_TOK_MINUS | BUSTER_WF_CLS_DUP, WF_TOK_DOT, BUSTER_WF_CLS_SLASH,
    WF_TOK_INT, WF_TOK_INT, WF_TOK_INT, WF_TOK_INT,
    WF_TOK_INT, WF_TOK_INT, WF_TOK_INT, WF_TOK_INT,
    WF_TOK_INT, WF_TOK_INT, WF_TOK_COLON, WF_TOK_SEMI,
    WF_TOK_LT | BUSTER_WF_CLS_DUP, WF_TOK_ASSIGN, WF_TOK_GT | BUSTER_WF_CLS_DUP, WF_TOK_QUESTION,
};

static const uint8_t pin_ascii_lut_hi[64] __attribute__((aligned(64))) = {
    BUSTER_WF_CLS_RARE, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_LBRACKET,
    BUSTER_WF_CLS_BSLASH, WF_TOK_RBRACKET, WF_TOK_BITXOR, WF_TOK_IDENT,
    BUSTER_WF_CLS_RARE, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_LBRACE,
    WF_TOK_BITOR | BUSTER_WF_CLS_DUP, WF_TOK_RBRACE, WF_TOK_BITNOT, BUSTER_WF_CLS_RARE,
};


// Each bit denotes one possible second byte of an operator. The two tables can be
// looked up in parallel with classification. '/' already takes the comment path, and '%' the rare one (its digraphs,
// #5303). The bit assignments in pin_op_second also encode '->', and the digraphs '<:' '<%' ':>', without a separate
// test; no other pair of these bytes matches ('::', ':<', '<>' stay two tokens).
static const uint8_t pin_op_first[128] __attribute__((aligned(64))) = {
    ['='] = 1, ['!'] = 1, ['*'] = 1, ['^'] = 1,
    ['+'] = 1 | 2, ['-'] = 1 | 4 | 8, ['>'] = 1 | 8, ['<'] = 1 | 16,
    ['&'] = 1 | 32, ['|'] = 1 | 64, [':'] = 8,
};
static const uint8_t pin_op_second[128] __attribute__((aligned(64))) = {
    ['='] = 1, ['+'] = 2, ['-'] = 4, ['>'] = 8, ['<'] = 16, ['&'] = 32, ['|'] = 64, [':'] = 16,
};

// The 18 operator pairs the tables match and the digraphs '<:' and ':>' have distinct (cls + v_next) & 127 indices
// ('&' carries no BUSTER_WF_CLS_DUP so that '&=' leaves '<:' its slot). '<%' is fixed up by the rare path's '%'.
#define BUSTER_WF_M_LO(c, ch) ((((uint32_t)(c) + (uint32_t)(ch)) & 127u))
#define BUSTER_WF_M_HI(c, ch) ((((uint32_t)(c) + (uint32_t)(ch)) & 127u) - 64u)
static const uint8_t pin_op_merge_lo[64] __attribute__((aligned(64))) = {
    [BUSTER_WF_M_LO(WF_TOK_PLUS | BUSTER_WF_CLS_DUP, '+')]  = WF_TOK_INC,
    [BUSTER_WF_M_LO(WF_TOK_MINUS | BUSTER_WF_CLS_DUP, '-')] = WF_TOK_DEC,
    [BUSTER_WF_M_LO(WF_TOK_BITOR | BUSTER_WF_CLS_DUP, '=')] = WF_TOK_OR_ASSIGN,
#if BUSTER_WF_CXX
    [BUSTER_WF_M_LO(WF_TOK_LT | BUSTER_WF_CLS_DUP, ':')]    = BUSTER_WF_CLS_LT_COLON,
#else
    [BUSTER_WF_M_LO(WF_TOK_LT | BUSTER_WF_CLS_DUP, ':')]    = WF_TOK_LBRACKET,
#endif
    [BUSTER_WF_M_LO(WF_TOK_LT | BUSTER_WF_CLS_DUP, '<')]    = WF_TOK_SHL,
    [BUSTER_WF_M_LO(WF_TOK_LT | BUSTER_WF_CLS_DUP, '=')]    = WF_TOK_LE,
    [BUSTER_WF_M_LO(WF_TOK_GT | BUSTER_WF_CLS_DUP, '=')]    = WF_TOK_GE,
    [BUSTER_WF_M_LO(WF_TOK_GT | BUSTER_WF_CLS_DUP, '>')]    = WF_TOK_SHR,
    [BUSTER_WF_M_LO(WF_TOK_PLUS | BUSTER_WF_CLS_DUP, '=')]  = WF_TOK_ADD_ASSIGN,
    [BUSTER_WF_M_LO(WF_TOK_MINUS | BUSTER_WF_CLS_DUP, '=')] = WF_TOK_SUB_ASSIGN,
    [BUSTER_WF_M_LO(WF_TOK_MINUS | BUSTER_WF_CLS_DUP, '>')] = WF_TOK_ARROW,
};

static const uint8_t pin_op_merge_hi[64] __attribute__((aligned(64))) = {
    [BUSTER_WF_M_HI(WF_TOK_AMP, '&')]                       = WF_TOK_LAND,
    [BUSTER_WF_M_HI(WF_TOK_AMP, '=')]                       = WF_TOK_AND_ASSIGN,
    [BUSTER_WF_M_HI(WF_TOK_COLON, '>')]                     = WF_TOK_RBRACKET,
    [BUSTER_WF_M_HI(WF_TOK_ASSIGN, '=')]                    = WF_TOK_EQ,
    [BUSTER_WF_M_HI(WF_TOK_BITOR | BUSTER_WF_CLS_DUP, '|')] = WF_TOK_LOR,
    [BUSTER_WF_M_HI(WF_TOK_BITXOR, '=')]                    = WF_TOK_XOR_ASSIGN,
    [BUSTER_WF_M_HI(WF_TOK_STAR, '=')]                      = WF_TOK_MUL_ASSIGN,
    [BUSTER_WF_M_HI(WF_TOK_SLASH, '=')]                     = WF_TOK_DIV_ASSIGN,
    [BUSTER_WF_M_HI(WF_TOK_LNOT, '=')]                      = WF_TOK_NE,
};
#undef BUSTER_WF_M_LO
#undef BUSTER_WF_M_HI


// Add the column for the byte on the right to these codes only.
// The unmodified token kinds 0..28 use their own slots below.
enum
{
    BUSTER_WF_HEAD_ASSIGN = 29,
    BUSTER_WF_HEAD_LNOT = 30,
    BUSTER_WF_HEAD_STAR = 31,
    BUSTER_WF_HEAD_BITXOR = 32,
    BUSTER_WF_HEAD_PLUS = 33,
    BUSTER_WF_HEAD_MINUS = 34,
    BUSTER_WF_HEAD_GT = 35,
    BUSTER_WF_HEAD_LT = 36,
    BUSTER_WF_HEAD_AMP = 37,
    BUSTER_WF_HEAD_BITOR = 38,
    BUSTER_WF_HEAD_COLON = 39,
};

static const uint8_t dense_ascii_lut_lo[64] __attribute__((aligned(64))) = {
    // Control bytes: NUL (which the source pad is), tab, LF, VT, FF and CR are white space, the rest stray (#5914).
    0, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, 0, 0, 0,
    0, 0, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    0, BUSTER_WF_HEAD_LNOT, BUSTER_WF_CLS_STR, BUSTER_WF_CLS_HASH,
    WF_TOK_IDENT, BUSTER_WF_CLS_RARE, BUSTER_WF_HEAD_AMP, BUSTER_WF_CLS_CHAR,
    WF_TOK_LPAREN, WF_TOK_RPAREN, BUSTER_WF_HEAD_STAR, BUSTER_WF_HEAD_PLUS,
    WF_TOK_COMMA, BUSTER_WF_HEAD_MINUS, WF_TOK_DOT, BUSTER_WF_CLS_SLASH,
    WF_TOK_INT, WF_TOK_INT, WF_TOK_INT, WF_TOK_INT,
    WF_TOK_INT, WF_TOK_INT, WF_TOK_INT, WF_TOK_INT,
    WF_TOK_INT, WF_TOK_INT, BUSTER_WF_HEAD_COLON, WF_TOK_SEMI,
    BUSTER_WF_HEAD_LT, BUSTER_WF_HEAD_ASSIGN, BUSTER_WF_HEAD_GT, WF_TOK_QUESTION,
};

static const uint8_t dense_ascii_lut_hi[64] __attribute__((aligned(64))) = {
    BUSTER_WF_CLS_RARE, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_LBRACKET,
    BUSTER_WF_CLS_BSLASH, WF_TOK_RBRACKET, BUSTER_WF_HEAD_BITXOR, WF_TOK_IDENT,
    BUSTER_WF_CLS_RARE, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_LBRACE,
    BUSTER_WF_HEAD_BITOR, WF_TOK_RBRACE, WF_TOK_BITNOT, BUSTER_WF_CLS_RARE,
};


// The last column also distinguishes the two digraphs from the regular shifts.
static const uint8_t dense_op_column[128] __attribute__((aligned(64))) = {
    ['='] = 11u,
    ['+'] = 22u,
    ['-'] = 33u,
    ['>'] = 44u,
    ['<'] = 55u,
    ['&'] = 66u,
    ['|'] = 77u,
    [':'] = 88u,
};

#if BUSTER_WF_CXX
#define BUSTER_WF_DIGRAPH_LT BUSTER_WF_CLS_LT_COLON
#else
#define BUSTER_WF_DIGRAPH_LT WF_TOK_LBRACKET
#endif

// Slot 0..28 passes through. The remaining nine columns of eleven
// entries give the final kind and the bit consuming a second byte.
static const uint8_t dense_op_edge[128] __attribute__((aligned(64))) = {
    0u, 1u, 2u, 3u,
    4u, 5u, 6u, 7u,
    8u, 9u, 10u, 11u,
    12u, 13u, 14u, 15u,
    16u, 17u, 18u, 19u,
    20u, 21u, 22u, 23u,
    24u, 25u, 26u, 27u,
    28u, WF_TOK_ASSIGN, WF_TOK_LNOT, WF_TOK_STAR,
    WF_TOK_BITXOR, WF_TOK_PLUS, WF_TOK_MINUS, WF_TOK_GT,
    WF_TOK_LT, WF_TOK_AMP, WF_TOK_BITOR, WF_TOK_COLON,
    0x80u | WF_TOK_EQ, 0x80u | WF_TOK_NE, 0x80u | WF_TOK_MUL_ASSIGN, 0x80u | WF_TOK_XOR_ASSIGN,
    0x80u | WF_TOK_ADD_ASSIGN, 0x80u | WF_TOK_SUB_ASSIGN, 0x80u | WF_TOK_GE, 0x80u | WF_TOK_LE,
    0x80u | WF_TOK_AND_ASSIGN, 0x80u | WF_TOK_OR_ASSIGN, WF_TOK_COLON, WF_TOK_ASSIGN,
    WF_TOK_LNOT, WF_TOK_STAR, WF_TOK_BITXOR, 0x80u | WF_TOK_INC,
    WF_TOK_MINUS, WF_TOK_GT, WF_TOK_LT, WF_TOK_AMP,
    WF_TOK_BITOR, WF_TOK_COLON, WF_TOK_ASSIGN, WF_TOK_LNOT,
    WF_TOK_STAR, WF_TOK_BITXOR, WF_TOK_PLUS, 0x80u | WF_TOK_DEC,
    WF_TOK_GT, WF_TOK_LT, WF_TOK_AMP, WF_TOK_BITOR,
    WF_TOK_COLON, WF_TOK_ASSIGN, WF_TOK_LNOT, WF_TOK_STAR,
    WF_TOK_BITXOR, WF_TOK_PLUS, 0x80u | WF_TOK_ARROW, 0x80u | WF_TOK_SHR,
    WF_TOK_LT, WF_TOK_AMP, WF_TOK_BITOR, 0x80u | WF_TOK_RBRACKET,
    WF_TOK_ASSIGN, WF_TOK_LNOT, WF_TOK_STAR, WF_TOK_BITXOR,
    WF_TOK_PLUS, WF_TOK_MINUS, WF_TOK_GT, 0x80u | WF_TOK_SHL,
    WF_TOK_AMP, WF_TOK_BITOR, WF_TOK_COLON, WF_TOK_ASSIGN,
    WF_TOK_LNOT, WF_TOK_STAR, WF_TOK_BITXOR, WF_TOK_PLUS,
    WF_TOK_MINUS, WF_TOK_GT, WF_TOK_LT, 0x80u | WF_TOK_LAND,
    WF_TOK_BITOR, WF_TOK_COLON, WF_TOK_ASSIGN, WF_TOK_LNOT,
    WF_TOK_STAR, WF_TOK_BITXOR, WF_TOK_PLUS, WF_TOK_MINUS,
    WF_TOK_GT, WF_TOK_LT, WF_TOK_AMP, 0x80u | WF_TOK_LOR,
    WF_TOK_COLON, WF_TOK_ASSIGN, WF_TOK_LNOT, WF_TOK_STAR,
    WF_TOK_BITXOR, WF_TOK_PLUS, WF_TOK_MINUS, WF_TOK_GT,
    0x80u | BUSTER_WF_DIGRAPH_LT, WF_TOK_AMP, WF_TOK_BITOR, WF_TOK_COLON,
};
#undef BUSTER_WF_DIGRAPH_LT


static const uint8_t sparse_ascii_lut_lo[64] __attribute__((aligned(64))) = {
    // Control bytes: NUL (which the source pad is), tab, LF, VT, FF and CR are white space, the rest stray (#5914).
    0, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, 0, 0, 0,
    0, 0, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE, BUSTER_WF_CLS_RARE,
    0, WF_TOK_LNOT, BUSTER_WF_CLS_STR, BUSTER_WF_CLS_HASH,
    WF_TOK_IDENT, BUSTER_WF_CLS_RARE, WF_TOK_AMP, BUSTER_WF_CLS_CHAR,
    WF_TOK_LPAREN, WF_TOK_RPAREN, WF_TOK_STAR, WF_TOK_PLUS,
    WF_TOK_COMMA, WF_TOK_MINUS, WF_TOK_DOT, BUSTER_WF_CLS_SLASH,
    WF_TOK_INT, WF_TOK_INT, WF_TOK_INT, WF_TOK_INT,
    WF_TOK_INT, WF_TOK_INT, WF_TOK_INT, WF_TOK_INT,
    WF_TOK_INT, WF_TOK_INT, WF_TOK_COLON, WF_TOK_SEMI,
    WF_TOK_LT, WF_TOK_ASSIGN, WF_TOK_GT, WF_TOK_QUESTION,
};

static const uint8_t sparse_ascii_lut_hi[64] __attribute__((aligned(64))) = {
    BUSTER_WF_CLS_RARE, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_LBRACKET,
    BUSTER_WF_CLS_BSLASH, WF_TOK_RBRACKET, WF_TOK_BITXOR, WF_TOK_IDENT,
    BUSTER_WF_CLS_RARE, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT,
    WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_IDENT, WF_TOK_LBRACE,
    WF_TOK_BITOR, WF_TOK_RBRACE, WF_TOK_BITNOT, BUSTER_WF_CLS_RARE,
};


// Slot shifts for the eight possible second bytes of operators. For every
// plain first kind, the only nonzero result of the shifted lookup is an
// accepted pair. The result changes the plain token to its combined kind.
static const uint8_t sparse_op_column[128] __attribute__((aligned(64))) = {
    ['='] = 22u,
    ['+'] = 86u,
    ['-'] = 107u,
    ['>'] = 3u,
    ['<'] = 91u,
    ['&'] = 93u,
    ['|'] = 75u,
    [':'] = 111u,
};

#if BUSTER_WF_CXX
#define BUSTER_WF_DIGRAPH_LT BUSTER_WF_CLS_LT_COLON
#else
#define BUSTER_WF_DIGRAPH_LT WF_TOK_LBRACKET
#endif

static const uint8_t sparse_op_edge[128] __attribute__((aligned(64))) = {
    [(WF_TOK_ASSIGN + 22u) & 127u] = WF_TOK_ASSIGN ^ WF_TOK_EQ,
    [(WF_TOK_LNOT + 22u) & 127u] = WF_TOK_LNOT ^ WF_TOK_NE,
    [(WF_TOK_STAR + 22u) & 127u] = WF_TOK_STAR ^ WF_TOK_MUL_ASSIGN,
    [(WF_TOK_BITXOR + 22u) & 127u] = WF_TOK_BITXOR ^ WF_TOK_XOR_ASSIGN,
    [(WF_TOK_PLUS + 22u) & 127u] = WF_TOK_PLUS ^ WF_TOK_ADD_ASSIGN,
    [(WF_TOK_MINUS + 22u) & 127u] = WF_TOK_MINUS ^ WF_TOK_SUB_ASSIGN,
    [(WF_TOK_GT + 22u) & 127u] = WF_TOK_GT ^ WF_TOK_GE,
    [(WF_TOK_LT + 22u) & 127u] = WF_TOK_LT ^ WF_TOK_LE,
    [(WF_TOK_AMP + 22u) & 127u] = WF_TOK_AMP ^ WF_TOK_AND_ASSIGN,
    [(WF_TOK_BITOR + 22u) & 127u] = WF_TOK_BITOR ^ WF_TOK_OR_ASSIGN,
    [(WF_TOK_PLUS + 86u) & 127u] = WF_TOK_PLUS ^ WF_TOK_INC,
    [(WF_TOK_MINUS + 107u) & 127u] = WF_TOK_MINUS ^ WF_TOK_DEC,
    [(WF_TOK_MINUS + 3u) & 127u] = WF_TOK_MINUS ^ WF_TOK_ARROW,
    [(WF_TOK_GT + 3u) & 127u] = WF_TOK_GT ^ WF_TOK_SHR,
    [(WF_TOK_LT + 91u) & 127u] = WF_TOK_LT ^ WF_TOK_SHL,
    [(WF_TOK_AMP + 93u) & 127u] = WF_TOK_AMP ^ WF_TOK_LAND,
    [(WF_TOK_BITOR + 75u) & 127u] = WF_TOK_BITOR ^ WF_TOK_LOR,
    [(WF_TOK_LT + 111u) & 127u] = WF_TOK_LT ^ BUSTER_WF_DIGRAPH_LT,
    [(WF_TOK_COLON + 3u) & 127u] = WF_TOK_COLON ^ WF_TOK_RBRACKET,
};
#undef BUSTER_WF_DIGRAPH_LT


typedef struct Edge Edge;
struct Edge
{
    unsigned kind;
    unsigned paired;
    unsigned state;
};

static unsigned group(unsigned cls)
{
    return cls < 3u ? cls : cls >= 128u ? 4u : 3u;
}

static int equal(Edge a, Edge b)
{
    return a.kind == b.kind && a.paired == b.paired && a.state == b.state;
}

int main(void)
{
    unsigned failures = 0u;
    unsigned transitions = 0u;
    for (unsigned c = 0u; c < 256u; c += 1u)
    {
        const unsigned p = (c & 128u) | (c & 64u ? pin_ascii_lut_hi[c & 63u] : pin_ascii_lut_lo[c & 63u]);
        const unsigned d = (c & 128u) | (c & 64u ? dense_ascii_lut_hi[c & 63u] : dense_ascii_lut_lo[c & 63u]);
        const unsigned s = (c & 128u) | (c & 64u ? sparse_ascii_lut_hi[c & 63u] : sparse_ascii_lut_lo[c & 63u]);
        for (unsigned r = 0u; r < 256u; r += 1u)
        {
            const unsigned j = r < 128u ? r : 127u;
            const unsigned join = p < 128u && (pin_op_first[c & 127u] & pin_op_second[j]) != 0u;
            const unsigned at = (p + r) & 127u;
            const unsigned old = at < 64u ? pin_op_merge_lo[at] : pin_op_merge_hi[at - 64u];
            const unsigned compact = dense_op_edge[(d + (d > 28u && d < 128u ? dense_op_column[j] : 0u)) & 127u];
            const unsigned delta = sparse_op_edge[(s + sparse_op_column[j]) & 127u];
            const Edge a = { p < 128u ? (join ? old : p & 63u) : 0u, join, group(p) };
            const Edge b = { d < 128u ? compact & 127u : 0u, d < 128u && (compact & 128u) != 0u, group(d) };
            const Edge z = { s < 128u ? s ^ delta : 0u, s < 128u && delta != 0u, group(s) };
            transitions += join;
            if (!equal(a, b) || !equal(a, z))
            {
                if (failures < 3u)
                {
                    fprintf(stderr, "%u %u, kinds %u %u %u\n", c, r, a.kind, b.kind, z.kind);
                }
                failures += 1u;
            }
        }
    }
    printf("CXX=%u pairs=65536 accepting=%u failures=%u\n", (unsigned)BUSTER_WF_CXX, transitions, failures);
    return failures != 0u;
}
