// Measurement only: user instructions, cycles and mispredicts of each file-scope declaration by kind, read with rdpmc.
#include <linux/perf_event.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <x86intrin.h>
#include <stdlib.h>
#ifndef FSK_PAT
#define FSK_PAT 0
#endif
enum { FSK_MISC, FSK_TD_FAST, FSK_PROTO, FSK_PROTO_ATTR, FSK_PROTO_SLOWSPEC, FSK_PROTO_SLOWSPEC_ATTR, FSK_PROTO_FULL, FSK_INLINE, FSK_FNDEF, FSK_OBJ,
       FSK_TD_STRUCT, FSK_TD_ENUM, FSK_TD_PLAIN, FSK_STRUCT, FSK_ENUM, FSK_SLOW, FSK_RUN, FSK_N };
static const char* const fsk_names[FSK_N] = { "misc", "typedef struct T N", "prototype", "prototype+attr", "prototype slow spec", "prototype slow spec+attr", "prototype parsed now", "inline deferred",
    "function definition", "object", "typedef struct {}", "typedef enum {}", "typedef other", "struct {}", "enum {}", "other slow", "new path" };
static struct perf_event_mmap_page* fsk_pc[3];
static uint64_t fsk_v[FSK_N][3], fsk_n[FSK_N], fsk_t[FSK_N], fsk_last[3], fsk_flush[3], fsk_fl0[3], fsk_ovh[3], fsk_unused, fsk_lazy, fsk_first[3], fsk_unused_toks, fsk_lazy_toks;
static uint64_t fsk_done, fsk_learn;
static uint32_t fsk_kind = FSK_MISC, fsk_open, fsk_p0;
static inline __attribute__((always_inline)) uint64_t fsk_rd(uint32_t i)
{
    struct perf_event_mmap_page* const pc = fsk_pc[i];
    uint32_t seq; uint64_t c;
    do { seq = pc->lock; __asm__ volatile("" ::: "memory"); const uint32_t ix = pc->index; c = (uint64_t)pc->offset; int64_t v = (int64_t)__rdpmc((int)ix - 1); v <<= 64 - pc->pmc_width; v >>= 64 - pc->pmc_width; c += (uint64_t)v; __asm__ volatile("" ::: "memory"); } while (pc->lock != seq);
    return c;
}
static __attribute__((noinline)) void fsk_init(void)
{
    static const uint64_t cfg[3] = { PERF_COUNT_HW_INSTRUCTIONS, PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_BRANCH_MISSES };
    for (uint32_t i = 0; i < 3; i++)
    {
        struct perf_event_attr a = { .type = PERF_TYPE_HARDWARE, .size = sizeof a, .config = cfg[i], .exclude_kernel = 1, .exclude_hv = 1, .pinned = 1 };
        const int fd = (int)syscall(SYS_perf_event_open, &a, 0, -1, -1, 0);
        if (fd < 0) { fprintf(stderr, "fsk: no counter\n"); _exit(9); }
        fsk_pc[i] = mmap(NULL, 4096, PROT_READ, MAP_SHARED, fd, 0);
    }
    uint64_t best[3] = { ~0ull, ~0ull, ~0ull };
    for (int r = 0; r < 200; r++) { uint64_t a[3], b[3]; for (uint32_t i = 0; i < 3; i++) a[i] = fsk_rd(i); for (uint32_t i = 0; i < 3; i++) b[i] = fsk_rd(i); for (uint32_t i = 0; i < 3; i++) if (b[i] - a[i] < best[i]) best[i] = b[i] - a[i]; }
    for (uint32_t i = 0; i < 3; i++) { fsk_ovh[i] = best[i]; fsk_first[i] = fsk_rd(i); }
}
static const char* const fsk_kn[256] = { [0] = "eof", [1] = "ident", [2] = "int", [3] = "str", [4] = "char", [5] = "int64", [6] = "float", [7] = "spell", [16] = "(", [17] = ")", [18] = "{", [19] = "}", [20] = "[", [21] = "]", [22] = ";", [23] = ",", [24] = ":", [25] = "question", [26] = "dot", [27] = "arrow", [28] = "bitnot", [32] = "=", [33] = "add_assign", [34] = "sub_assign", [35] = "mul_assign", [36] = "div_assign", [37] = "mod_assign", [38] = "and_assign", [39] = "or_assign", [40] = "xor_assign", [41] = "shl_assign", [42] = "shr_assign", [43] = "lor", [44] = "land", [45] = "bitor", [46] = "bitxor", [47] = "&", [48] = "eq", [49] = "ne", [50] = "lt", [51] = "le", [52] = "gt", [53] = "ge", [54] = "shl", [55] = "shr", [56] = "plus", [57] = "minus", [58] = "*", [59] = "slash", [60] = "percent", [61] = "lnot", [62] = "dec", [63] = "inc", [64] = "base", [65] = "void", [66] = "char", [67] = "short", [68] = "int", [69] = "long", [70] = "unsigned", [71] = "signed", [72] = "struct", [73] = "union", [74] = "enum", [75] = "typedef", [76] = "static", [77] = "extern", [78] = "const", [79] = "volatile", [80] = "inline", [81] = "restrict", [82] = "return", [83] = "if", [84] = "else", [85] = "while", [86] = "for", [87] = "do", [88] = "break", [89] = "continue", [90] = "switch", [91] = "case", [92] = "default", [93] = "sizeof", [94] = "goto", [95] = "bool", [96] = "float", [97] = "double", [98] = "auto", [99] = "register", [100] = "alignof", [101] = "generic", [102] = "static_assert", [103] = "attribute", [104] = "extension", [105] = "asm", [106] = "int128", [107] = "complex", [108] = "noreturn", [109] = "thread_local", [110] = "alignas", [111] = "typeof", [112] = "builtin_va_start", [113] = "builtin_va_arg", [114] = "builtin_va_end", [115] = "builtin_va_copy", [116] = "builtin_offsetof", [117] = "builtin_clzll", [118] = "builtin_clz", [119] = "builtin_ctz", [120] = "builtin_ctzll", [121] = "builtin_inff", [122] = "builtin_inf", [123] = "builtin_nanf", [124] = "builtin_expect", [125] = "builtin_bswap16", [126] = "builtin_bswap32", [127] = "builtin_bswap64", [128] = "atomic_load_n", [129] = "atomic_store_n", [130] = "sync_synchronize", [131] = "builtin_floor", [132] = "builtin_ceil", [133] = "atomic_exchange_n", [134] = "atomic_cmpxchg_n", [135] = "atomic_add_fetch", [136] = "atomic_sub_fetch", [137] = "atomic_fetch_add", [138] = "atomic_fetch_sub", [139] = "atomic_fetch_or", [140] = "atomic_fetch_and", [141] = "atomic_fetch_xor", [142] = "real", [143] = "imag", [144] = "builtin_signbit", [145] = "builtin_signbitf", [146] = "last", [147] = "macro_ident", [148] = "pp_param", [149] = "pp_paste", [150] = "pp_str", [151] = "pp_placemarker", [152] = "pp_empty", [153] = "pp_number", [154] = "pragma_pack", [155] = "raw_bytes", [156] = "pragma_op", [157] = "stray", [158] = "pp_va_opt_open", [159] = "pp_va_opt_close", [254] = "hash", [255] = "other" };
static WfEngine* fsk_eng; static int fsk_pat = -1; static uint32_t fsk_prelim;
static __attribute__((noinline)) void fsk_pattern(uint32_t p)
{
    const WfTile* const t = fsk_eng->tile; char b[600]; int n = 0; uint32_t q = fsk_p0; bool named = false; uint32_t body = 0;
    const uint32_t lim = (fsk_kind == FSK_PROTO_ATTR || fsk_kind == FSK_PROTO_SLOWSPEC_ATTR) ? 0u : 14u;
    if (lim == 0u)
    {   // only the attributes: identifiers behind the parameter list
        while (q < p && t->kind[q] != WF_TOK_KW_ATTRIBUTE && t->kind[q] != WF_TOK_KW_ASM && t->kind[q] != WF_TOK_KW_EXTENSION) q++;
        while (q < p && n < 500) { if (t->kind[q] == WF_TOK_IDENT) n += snprintf(b + n, 100, "%.*s ", (int)fsk_eng->ident_str_len[t->data[q]], (const char*)wf_ident_ptr(fsk_eng, t->data[q])); else if (t->kind[q] == WF_TOK_KW_ASM) n += snprintf(b + n, 100, "ASM "); q++; }
    }
    for (uint32_t i = 0; i < lim && q < p; i++, q++)
    {
        const uint8_t k = t->kind[q]; const char* w = fsk_kn[k] ? fsk_kn[k] : "?";
        if (k == WF_TOK_IDENT) { w = (!named && wf_bind_sym_kind(fsk_eng->binds[t->data[q]]) == WF_SYM_TYPEDEF && t->kind[q + 1] != WF_TOK_SEMI && t->kind[q + 1] != WF_TOK_LPAREN) ? "T" : "name"; if (w[0] == 'n') named = true; }
        n += snprintf(b + n, 60, "%s ", w); if (named && k == WF_TOK_LPAREN) break; (void)body;
    }
    b[n > 0 ? n : 0] = 0; fprintf(stderr, "PAT\t%s\t%s\n", fsk_names[fsk_kind], b);
}
static __attribute__((noinline)) void fsk_close(uint32_t p)
{
    uint64_t c[3];
    for (uint32_t i = 0; i < 3; i++) c[i] = fsk_rd(i);
    if (fsk_open) { fsk_n[fsk_kind]++; fsk_t[fsk_kind] += p - fsk_p0; for (uint32_t i = 0; i < 3; i++) { const int64_t d = (int64_t)(c[i] - fsk_last[i] - fsk_flush[i] - fsk_ovh[i]); fsk_v[fsk_kind][i] += d > 0 ? (uint64_t)d : 0u; } }
    fsk_pat = FSK_PAT;
    if (fsk_pat && fsk_open && fsk_kind != FSK_MISC && fsk_kind != FSK_PROTO && fsk_kind != FSK_FNDEF) fsk_pattern(p);
    fsk_kind = FSK_MISC; fsk_open = 0; fsk_p0 = p; fsk_flush[0] = fsk_flush[1] = fsk_flush[2] = 0;
}
static inline __attribute__((always_inline)) void fsk_begin(uint32_t p)
{
    if (__builtin_expect(fsk_pc[0] == NULL, 0)) fsk_init();
    if (fsk_open) fsk_close(p);
    fsk_open = 1; fsk_p0 = p;
    for (uint32_t i = 0; i < 3; i++) fsk_last[i] = fsk_rd(i);
}
static uint32_t fsk_depth;
static __attribute__((noinline)) void fsk_flush_in(void) { if (fsk_pc[0] && fsk_depth++ == 0) for (uint32_t i = 0; i < 3; i++) fsk_fl0[i] = fsk_rd(i); }
static __attribute__((noinline)) void fsk_flush_out(void) { if (fsk_pc[0] && --fsk_depth == 0) for (uint32_t i = 0; i < 3; i++) fsk_flush[i] += fsk_rd(i) - fsk_fl0[i]; }
static uint32_t fsk_slow_kind(const uint8_t* k, uint32_t p)
{
    uint32_t r = FSK_SLOW, q = p, td = 0;
    while (k[q] == WF_TOK_KW_TYPEDEF || k[q] == WF_TOK_KW_CONST || k[q] == WF_TOK_KW_VOLATILE || k[q] == WF_TOK_KW_EXTENSION || k[q] == WF_TOK_KW_STATIC || k[q] == WF_TOK_KW_EXTERN) { td |= k[q] == WF_TOK_KW_TYPEDEF; q++; }
    const uint8_t a = k[q]; uint32_t body = 0;
    if (a == WF_TOK_KW_STRUCT || a == WF_TOK_KW_UNION || a == WF_TOK_KW_ENUM) { uint32_t w = q + 1; while (k[w] == WF_TOK_KW_ATTRIBUTE) { uint32_t d = 0; w++; do { d += k[w] == WF_TOK_LPAREN; d -= k[w] == WF_TOK_RPAREN; w++; } while (d); } if (k[w] == WF_TOK_IDENT) w++; body = k[w] == WF_TOK_LBRACE; }
    if (td) r = body ? (a == WF_TOK_KW_ENUM ? FSK_TD_ENUM : FSK_TD_STRUCT) : FSK_TD_PLAIN; else if (body) r = a == WF_TOK_KW_ENUM ? FSK_ENUM : FSK_STRUCT;
    return r;
}
static __attribute__((noinline)) void fsk_unit_end(WfEngine* eng)
{
    for (uint32_t i = 1; i <= eng->lazy_proto_count; i++) { fsk_lazy++; fsk_lazy_toks += eng->lazy_protos[i].tok_len; if (eng->fn_proto_idx[eng->lazy_protos[i].name_id] == i) { fsk_unused++; fsk_unused_toks += eng->lazy_protos[i].tok_len; } }
}
static __attribute__((noinline)) void fsk_report(WfEngine* eng)
{
    if (fsk_pc[0])
    {
        uint64_t t[3]; for (uint32_t i = 0; i < 3; i++) t[i] = fsk_rd(i) - fsk_first[i];
        fsk_unit_end(eng);
        if (fsk_n[FSK_RUN]) fsk_n[FSK_RUN] = fsk_done;
        for (uint32_t k = 0; k < FSK_N; k++) if (fsk_n[k]) fprintf(stderr, "FSK\t%s\t%lu\t%lu\t%lu\t%lu\t%lu\n", fsk_names[k], fsk_n[k], fsk_t[k], fsk_v[k][0], fsk_v[k][1], fsk_v[k][2]);
        fsk_n[FSK_RUN] = fsk_done; fprintf(stderr, "FSKX\tdone %lu learnt %lu\n", fsk_done, fsk_learn);
        fprintf(stderr, "FSK\tALL\t0\t0\t%lu\t%lu\t%lu\n", t[0], t[1], t[2]);
        fprintf(stderr, "FSK\tLAZY\t%lu\t%lu\t%lu\t%lu\t0\n", fsk_lazy, fsk_lazy_toks, fsk_unused, fsk_unused_toks);
    }
}
