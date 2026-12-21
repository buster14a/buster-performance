// Equivalence check of a generated kernel: the token kinds are the engine's own values.
#include <immintrin.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
enum
{
    WF_TOK_LPAREN = 16,
    WF_TOK_RPAREN = 17,
    WF_TOK_RBRACE = 19,
    WF_TOK_SEMI = 22,
    WF_TOK_COMMA = 23,
};
#define SYNTH_CHECK
#define SYNTH_CHECK_LEN 11u
#define SYNTH_CHECK_ROUNDS 20000000u
#include "wf_scan_float_init_end.h"
