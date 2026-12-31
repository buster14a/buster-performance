// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Single TU experiment. The lexer ends the current run before processing an
// include and the main driver pops frames between runs. Mark the output of
// each expansion before moving on to the next run.
static unsigned char trial_token[262144];
static unsigned char trial_origin[524288];
static unsigned char trial_current;
static unsigned trial_total;
static unsigned trial_headers;
#ifdef ORIGIN_REPORT
static unsigned char trial_both[524288];
static unsigned char trial_state[524288];
static unsigned char trial_full[524288];
static unsigned char trial_result[524288];
static unsigned char trial_read[65536];
static unsigned short trial_prototype[524288];
#define TRIAL_NOTE(id) trial_both[id] |= trial_current
#define TRIAL_FULL(id) trial_full[id] = 1u
#define TRIAL_RESULT(id) trial_result[id] = 1u
#define TRIAL_READ(pi) trial_read[pi] = 1u
#else
#define TRIAL_NOTE(id) ((void)0)
#define TRIAL_FULL(id) ((void)0)
#define TRIAL_RESULT(id) ((void)0)
#define TRIAL_READ(pi) ((void)0)
#endif

#define TRIAL_BIND(eng, id, val) do { \
    if (trial_current && (eng)->local_scope_depth == 0u && (eng)->undo_count == 0u) \
    { \
        const unsigned trial_kind = wf_bind_sym_kind(val); \
        if ((trial_kind >= WF_SYM_GLOBAL_DATA && trial_kind <= WF_SYM_TYPEDEF) || trial_kind == WF_SYM_TLS) \
        { \
            if ((id) >= sizeof(trial_origin)) __builtin_trap(); \
            TRIAL_NOTE(id); \
            trial_origin[id] = trial_current; \
        } \
    } \
} while (0)

static void trial_mark(unsigned first, unsigned last, unsigned included)
{
    if (first > last || last > sizeof(trial_token)) __builtin_trap();
    for (unsigned i = first; i < last; ++i) trial_token[i] = 1u + included;
    trial_total += last - first;
    if (included) trial_headers += last - first;
}
