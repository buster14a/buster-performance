// ppspine.c: prototype and census of a data-parallel C preprocessor's ordered core.
//
// Layer 0 (digest): a pure function of a file's bytes. An AVX-512 pass writes five bitmasks a 64-byte block;
//   a mask-driven pass turns them into the file's directive table (kind, logical line, conditional links) and
//   its text runs. The only state that crosses an unspliced newline is "inside a block comment", so a file cut
//   at any newline is scanned from both states and the pieces compose (--verify-chunks).
// Layer 1 (spine): interprets directive tables in include order against a versioned macro store. It never
//   reads a text line. It logs every write (define/undef) and every read of macro state (the facts a
//   conditional or an include operand consulted), which is what the census needs.
// Census: what the spine costs, how its reads depend on earlier writes (file transformers, chunk speculation,
//   rounds), and what the text side needs from the store (versions, validity of flattened templates,
//   invocations that cross directives).
//
// Not a preprocessor: text is never expanded. Validated against clang's final macro table (-dM) and its list
// of entered headers (-H).

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <immintrin.h>
#include <malloc.h>
#include <linux/perf_event.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

// ---------------------------------------------------------------------------------------------------------
// Utilities
// ---------------------------------------------------------------------------------------------------------

static void die(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "ppspine: ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    exit(2);
}

static void* xmalloc(size_t n)
{
    void* p = malloc(n ? n : 1);
    if (!p)
    {
        die("out of memory");
    }
    return p;
}

static void* xrealloc(void* p, size_t n)
{
    p = realloc(p, n ? n : 1);
    if (!p)
    {
        die("out of memory");
    }
    return p;
}

#define VEC(T) struct { T* v; uint32_t n, cap; }
#define vec_push(vec, x) do { if ((vec).n == (vec).cap) { (vec).cap = (vec).cap ? (vec).cap * 2 : 16; (vec).v = xrealloc((vec).v, sizeof(*(vec).v) * (vec).cap); } (vec).v[(vec).n++] = (x); } while (0)
#define vec_free(vec) do { free((vec).v); (vec).v = NULL; (vec).n = (vec).cap = 0; } while (0)

typedef struct ArenaBlock ArenaBlock;
struct ArenaBlock
{
    ArenaBlock* next;
    size_t used, cap;
};
typedef struct
{
    ArenaBlock* head;
} Arena;

static void* arena_alloc(Arena* a, size_t n)
{
    n = (n + 15u) & ~(size_t)15u;
    if (!a->head || a->head->used + n > a->head->cap)
    {
        size_t cap = n > (1u << 20) ? n : (1u << 20);
        ArenaBlock* b = xmalloc(sizeof(ArenaBlock) + cap + 64);
        b->next = a->head;
        b->used = 0;
        b->cap = cap;
        a->head = b;
    }
    void* p = (uint8_t*)(a->head + 1) + a->head->used;
    a->head->used += n;
    return p;
}

static void arena_reset(Arena* a)
{
    ArenaBlock* b = a->head;
    while (b)
    {
        ArenaBlock* nx = b->next;
        free(b);
        b = nx;
    }
    a->head = NULL;
}

static uint64_t mix64(uint64_t x)
{
    x ^= x >> 32;
    x *= UINT64_C(0xd6e8feb86659fd93);
    x ^= x >> 32;
    x *= UINT64_C(0xd6e8feb86659fd93);
    x ^= x >> 32;
    return x;
}

static uint64_t hash_bytes(const uint8_t* p, uint32_t n)
{
    uint64_t h = UINT64_C(0x9e3779b97f4a7c15) ^ ((uint64_t)n * UINT64_C(0xff51afd7ed558ccd));
    while (n >= 8)
    {
        uint64_t w;
        memcpy(&w, p, 8);
        h = (h ^ w) * UINT64_C(0x9fb21c651e98df25);
        h ^= h >> 29;
        p += 8;
        n -= 8;
    }
    if (n)
    {
        // A masked load reads no byte past the name.
        const uint64_t w = (uint64_t)_mm_cvtsi128_si64(_mm_maskz_loadu_epi8((__mmask16)((1u << n) - 1u), p));
        h = (h ^ w) * UINT64_C(0x9fb21c651e98df25);
        h ^= h >> 29;
    }
    return mix64(h);
}

// perf counters (user cycles, instructions and branch misses of this thread); zero when unavailable.
static int g_perf_cyc = -1, g_perf_ins = -1, g_perf_bm = -1;

static void perf_open(void)
{
    struct perf_event_attr pe;
    memset(&pe, 0, sizeof(pe));
    pe.type = PERF_TYPE_HARDWARE;
    pe.size = sizeof(pe);
    pe.config = PERF_COUNT_HW_CPU_CYCLES;
    pe.exclude_kernel = 1;
    pe.exclude_hv = 1;
    g_perf_cyc = (int)syscall(SYS_perf_event_open, &pe, 0, -1, -1, 0);
    pe.config = PERF_COUNT_HW_INSTRUCTIONS;
    g_perf_ins = (int)syscall(SYS_perf_event_open, &pe, 0, -1, -1, 0);
    pe.config = PERF_COUNT_HW_BRANCH_MISSES;
    g_perf_bm = (int)syscall(SYS_perf_event_open, &pe, 0, -1, -1, 0);
}

typedef struct
{
    uint64_t cyc, ins, ns, bm;
} Stamp;

static Stamp stamp_now(void)
{
    Stamp s = {0, 0, 0, 0};
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    s.ns = (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
    if (g_perf_cyc >= 0 && read(g_perf_cyc, &s.cyc, 8) != 8)
    {
        s.cyc = 0;
    }
    if (g_perf_ins >= 0 && read(g_perf_ins, &s.ins, 8) != 8)
    {
        s.ins = 0;
    }
    if (g_perf_bm >= 0 && read(g_perf_bm, &s.bm, 8) != 8)
    {
        s.bm = 0;
    }
    return s;
}

// ---------------------------------------------------------------------------------------------------------
// Layer 0: the digest
// ---------------------------------------------------------------------------------------------------------

enum
{
    D_NULL = 0,
    D_DEFINE,
    D_UNDEF,
    D_INCLUDE,
    D_INCLUDE_NEXT,
    D_IMPORT,
    D_IF,
    D_IFDEF,
    D_IFNDEF,
    D_ELIF,
    D_ELIFDEF,
    D_ELIFNDEF,
    D_ELSE,
    D_ENDIF,
    D_LINE,
    D_ERROR,
    D_WARNING,
    D_PRAGMA,
    D_IDENT,
    D_OTHER,
    D_KINDS
};

static const char* const g_dir_names[D_KINDS] = {"null", "define", "undef", "include", "include_next", "import", "if", "ifdef", "ifndef", "elif",
                                                 "elifdef", "elifndef", "else", "endif", "line", "error", "warning", "pragma", "ident", "other"};

typedef struct
{
    uint32_t off;   // start of the logical line (L-line): the first byte after the previous L-line's newline
    uint32_t hash;  // offset of '#'
    uint32_t arg;   // offset after the directive's keyword
    uint32_t end;   // offset after the newline that ends the L-line (or the file's size)
    uint32_t line;  // physical line of '#', from 1
    uint32_t link;  // if/elif/else: index of the group's next elif/else/endif; endif: index of its if; else UINT32_MAX
    uint16_t depth; // conditional depth before this directive
    uint8_t kind;
    uint8_t simple; // no splice, comment or quote in the L-line: its operand can be read in place
    uint16_t nlen;  // define, undef, ifdef, ifndef, elifdef, elifndef: the length of the name after the keyword; 0 none
    uint32_t gid;   // that name: its offset from the scan, then (digest_names) its id among the process's directive names
} Dir;

typedef VEC(Dir) DirVec;

typedef struct
{
    uint64_t* nl;    // '\n'
    uint64_t* ev;    // events in code state: '#' first on its physical line, "/*", a backslash before a newline
    uint64_t* sp;    // specials: '"', '\'', "/*", "//", '\\', '\n'
    uint64_t* close; // "*/", the bit on '/'
    uint64_t* nb;    // bytes above 0x20
    uint32_t* cum;   // newlines before each block: a position's line by one popcount
    uint32_t blocks;
} Masks;

// The vector pass. `d` has 64 readable bytes past `n`.
static void masks_build(const uint8_t* d, uint32_t n, Masks* m)
{
    const uint32_t blocks = (n + 63u) / 64u + 1u;
    m->blocks = blocks;
    // One set of masks is alive at a time: a grow-only buffer, so that a file's digest pays no page faults for them.
    static uint64_t* scratch;
    static uint32_t scratch_blocks;
    if (blocks > scratch_blocks)
    {
        free(scratch);
        scratch_blocks = blocks + blocks / 2u + 1024u;
        scratch = xmalloc(sizeof(uint64_t) * scratch_blocks * 6u);
    }
    m->nl = scratch;
    m->ev = m->nl + blocks;
    m->sp = m->ev + blocks;
    m->close = m->sp + blocks;
    m->nb = m->close + blocks;
    m->cum = (uint32_t*)(m->nb + blocks);
    uint32_t cum = 0;
    const __m512i v_nl = _mm512_set1_epi8('\n');
    const __m512i v_bs = _mm512_set1_epi8('\\');
    const __m512i v_sl = _mm512_set1_epi8('/');
    const __m512i v_st = _mm512_set1_epi8('*');
    const __m512i v_dq = _mm512_set1_epi8('"');
    const __m512i v_sq = _mm512_set1_epi8('\'');
    const __m512i v_hs = _mm512_set1_epi8('#');
    const __m512i v_sp = _mm512_set1_epi8(' ');
    const __m512i v_cr = _mm512_set1_epi8('\r');
    uint64_t c_sl = 0, c_st = 0, c_bs = 0, c_bscr = 0; // bit 63 of the previous block's masks
    uint64_t c_start = 1;                                // the next byte starts a physical line
    uint64_t c_close = 0, c_open = 0, c_lastopen = 0;
    uint64_t c_run = 0;                                  // a line's leading blanks reach the block's end
    for (uint32_t b = 0; b < blocks; b += 1)
    {
        // The file's padding is zero bytes, which set no bit of any mask.
        const uint64_t base = (uint64_t)b * 64u;
        const __m512i x = _mm512_loadu_si512((const void*)(d + base));
        const uint64_t nl = _mm512_cmpeq_epi8_mask(x, v_nl);
        const uint64_t bs = _mm512_cmpeq_epi8_mask(x, v_bs);
        const uint64_t sl = _mm512_cmpeq_epi8_mask(x, v_sl);
        const uint64_t st = _mm512_cmpeq_epi8_mask(x, v_st);
        const uint64_t dq = _mm512_cmpeq_epi8_mask(x, v_dq);
        const uint64_t sq = _mm512_cmpeq_epi8_mask(x, v_sq);
        const uint64_t hs = _mm512_cmpeq_epi8_mask(x, v_hs);
        const uint64_t cr = _mm512_cmpeq_epi8_mask(x, v_cr);
        const uint64_t nb = _mm512_cmpgt_epu8_mask(x, v_sp);
        // Pairs, the bit on the second byte: "/*", "//", "*/".
        const uint64_t prev_sl = (sl << 1) | c_sl;
        const uint64_t prev_st = (st << 1) | c_st;
        const uint64_t open2 = st & prev_sl;
        const uint64_t lc2 = sl & prev_sl;
        const uint64_t close2 = sl & prev_st;
        // A backslash before a newline, or before "\r\n": the bit on the newline.
        const uint64_t prev_bs = (bs << 1) | c_bs;
        const uint64_t bscr = cr & prev_bs;
        const uint64_t splice = nl & (prev_bs | ((bscr << 1) | c_bscr));
        // '#' as the first byte above 0x20 on its physical line. Adding the line starts to the blanks carries
        // each start through its run of blanks to the first byte that is not one.
        const uint64_t blank = ~nb & ~nl;
        const uint64_t start = (nl << 1) | c_start;
        // A comment's close seeds too: "/* c */ # define" is a directive.
        const uint64_t seed = start | c_run | (close2 << 1) | c_close;
        uint64_t sum;
        const uint64_t carry = __builtin_add_overflow(blank, seed & blank, &sum);
        const uint64_t first = ((sum & ~blank) | (seed & ~blank)) & ~nl;
        const uint64_t hashfirst = first & hs;
        m->nl[b] = nl;
        m->cum[b] = cum;
        cum += (uint32_t)__builtin_popcountll(nl);
        // A line can end inside a comment only when the last of its "/*" and "*/" is a "/*" (a "*/" that shares its
        // '*' with a "/*" closes nothing when that "/*" opens). The markers of the block, packed: the one after each
        // "/*"; a newline among those ends such a line.
        const uint64_t vclose = close2 & ~((open2 << 1) | c_open);
        const uint64_t mk = open2 | vclose | nl;
        const uint64_t so = _pext_u64(open2, mk);
        const uint64_t pend = _pdep_u64((so << 1) | c_lastopen, mk) & nl;
        // Whether the block's last marker is a "/*": from the block alone, so that no pext is on the carried chain.
        const uint64_t top = (open2 >> (63u - (uint32_t)_lzcnt_u64(mk | 1u))) & 1u;
        c_lastopen = mk ? top : c_lastopen;
        m->ev[b] = hashfirst | pend | splice;
        m->sp[b] = dq | sq | open2 | lc2 | bs | nl;
        m->close[b] = close2;
        m->nb[b] = nb;
        c_sl = sl >> 63;
        c_st = st >> 63;
        c_bs = bs >> 63;
        c_bscr = bscr >> 63;
        c_start = nl >> 63;
        c_close = close2 >> 63;
        c_open = open2 >> 63;
        c_run = carry;
    }
}

static void masks_free(Masks* m)
{
    memset(m, 0, sizeof(*m));
}

// The first set bit of mask at or after pos and before end; end when there is none.
static inline uint32_t mask_next(const uint64_t* w, uint32_t pos, uint32_t end)
{
    uint32_t result = end;
    if (pos < end)
    {
        uint32_t b = pos >> 6;
        const uint32_t last = (end - 1u) >> 6;
        uint64_t x = w[b] & (~UINT64_C(0) << (pos & 63u));
        while (x == 0 && b < last)
        {
            b += 1;
            x = w[b];
        }
        if (x != 0)
        {
            const uint32_t p = (b << 6) + (uint32_t)__builtin_ctzll(x);
            if (p < end)
            {
                result = p;
            }
        }
    }
    return result;
}

// The last set bit of mask before pos and at or after lo; UINT32_MAX when there is none.
static inline uint32_t mask_prev(const uint64_t* w, uint32_t pos, uint32_t lo)
{
    uint32_t result = UINT32_MAX;
    if (pos > lo)
    {
        uint32_t b = (pos - 1u) >> 6;
        const uint32_t first = lo >> 6;
        const uint32_t sh = pos & 63u;
        uint64_t x = sh ? (w[b] & ((UINT64_C(1) << sh) - 1u)) : w[b];
        while (x == 0 && b > first)
        {
            b -= 1;
            x = w[b];
        }
        if (x != 0)
        {
            const uint32_t p = (b << 6) + 63u - (uint32_t)__builtin_clzll(x);
            if (p >= lo)
            {
                result = p;
            }
        }
    }
    return result;
}

// Newlines before pos.
static inline uint32_t lines_before(const Masks* m, uint32_t pos)
{
    const uint32_t b = pos >> 6;
    return m->cum[b] + (uint32_t)__builtin_popcountll(_bzhi_u64(m->nl[b], pos & 63u));
}

// How many bytes from p continue an identifier. The file's padding ends every run.
static inline uint32_t ident_run(const uint8_t* p)
{
    uint32_t n = 0;
    bool more = true;
    while (more)
    {
        const __m512i x = _mm512_loadu_si512((const void*)(p + n));
        const __mmask64 alpha = _mm512_cmplt_epu8_mask(_mm512_sub_epi8(_mm512_or_si512(x, _mm512_set1_epi8(0x20)), _mm512_set1_epi8('a')), _mm512_set1_epi8(26));
        const __mmask64 digit = _mm512_cmplt_epu8_mask(_mm512_sub_epi8(x, _mm512_set1_epi8('0')), _mm512_set1_epi8(10));
        const __mmask64 other = _mm512_cmpeq_epi8_mask(x, _mm512_set1_epi8('_')) | _mm512_cmpeq_epi8_mask(x, _mm512_set1_epi8('$')) | _mm512_movepi8_mask(x);
        const uint64_t stop = ~(uint64_t)(alpha | digit | other);
        const uint32_t k = stop ? (uint32_t)__builtin_ctzll(stop) : 64u;
        n += k;
        more = k == 64u;
    }
    return n;
}

// The keyword's kind: its bytes (at most 12) as two words, one multiply to a slot, one comparison.
typedef struct
{
    uint64_t w0, w1;
    uint8_t kind;
} KindSlot;
static KindSlot g_kind_slots[64];
static uint64_t g_kind_mul;

static inline void kind_words(const uint8_t* p, uint32_t n, uint64_t* w0, uint64_t* w1)
{
    const __m128i x = _mm_maskz_loadu_epi8((__mmask16)_bzhi_u32(0xffffu, n), p);
    *w0 = (uint64_t)_mm_cvtsi128_si64(x);
    *w1 = (uint64_t)_mm_extract_epi64(x, 1);
}

static void kind_init(void)
{
    static const struct
    {
        const char* s;
        uint8_t k;
    } tab[] = {{"define", D_DEFINE}, {"undef", D_UNDEF}, {"include", D_INCLUDE}, {"include_next", D_INCLUDE_NEXT}, {"import", D_IMPORT}, {"if", D_IF},
               {"ifdef", D_IFDEF}, {"ifndef", D_IFNDEF}, {"elif", D_ELIF}, {"elifdef", D_ELIFDEF}, {"elifndef", D_ELIFNDEF}, {"else", D_ELSE},
               {"endif", D_ENDIF}, {"line", D_LINE}, {"error", D_ERROR}, {"warning", D_WARNING}, {"pragma", D_PRAGMA}, {"ident", D_IDENT}, {"sccs", D_IDENT}};
    const size_t count = sizeof(tab) / sizeof(tab[0]);
    uint64_t mul = UINT64_C(0x9e3779b97f4a7c15);
    bool ok = false;
    while (!ok)
    {
        memset(g_kind_slots, 0, sizeof(g_kind_slots));
        ok = true;
        for (size_t i = 0; i < count && ok; i += 1)
        {
            char buf[16] = {0};
            const uint32_t n = (uint32_t)strlen(tab[i].s);
            memcpy(buf, tab[i].s, n);
            uint64_t w0, w1;
            kind_words((const uint8_t*)buf, n, &w0, &w1);
            KindSlot* sl = &g_kind_slots[((w0 ^ (w1 << 7)) * mul) >> 58];
            ok = sl->kind == 0;
            sl->w0 = w0;
            sl->w1 = w1;
            sl->kind = tab[i].k;
        }
        if (!ok)
        {
            mul = mix64(mul) | 1u;
        }
    }
    g_kind_mul = mul;
}

static inline uint8_t dir_kind(const uint8_t* p, uint32_t n)
{
    uint8_t k = D_OTHER;
    if (n <= 12u)
    {
        uint64_t w0, w1;
        kind_words(p, n, &w0, &w1);
        const KindSlot* sl = &g_kind_slots[((w0 ^ (w1 << 7)) * g_kind_mul) >> 58];
        k = (sl->w0 == w0 && sl->w1 == w1 && sl->kind) ? sl->kind : D_OTHER;
    }
    return k;
}

static inline bool is_ident_start(uint8_t c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '$' || c >= 0x80;
}

static inline bool is_ident_cont(uint8_t c)
{
    return is_ident_start(c) || (c >= '0' && c <= '9');
}

// Scanner states at an unspliced newline.
enum
{
    S_CODE = 0,
    S_COMMENT = 1
};

typedef struct
{
    DirVec dirs;        // links and depths are not set here: scan_link does that over a whole file
    uint32_t end_state; // S_CODE or S_COMMENT at the range's end
    uint32_t lines;     // newlines in the range
    // When started in a comment: where the L-line that the comment is part of ends, and the directive that the
    // rest of that L-line forms if nothing but blanks came before the comment.
    uint32_t tail_end;
    bool tail_has_dir;
    Dir tail_dir;
    bool tail_closed;     // the comment closes in the range
    bool tail_open;       // the L-line reopens a comment that is still open at the range's end
    bool tail_blank;      // nothing but blanks and comments follows the close in the L-line
    uint32_t end_ctx;     // when end_state is S_COMMENT: what the open L-line is (CTX_*)
    uint32_t end_lstart;  // and where it starts
    uint64_t event_lines; // L-lines that left the block skip
} Scan;

enum
{
    CTX_BLANK = 0, // only blanks and comments so far: a '#' after the comment starts a directive
    CTX_DIR = 1,   // the range's last directive is unfinished
    CTX_TEXT = 2,
    CTX_INHERIT = 3 // as the range found it (it started in a comment that it does not leave)
};

// Skips a block comment whose "/*" ends at `from` (the first byte that may start the closing pair's '*').
// Returns the offset after "*/", or `end` when the comment is not closed in the range.
static inline uint32_t skip_block_comment(const Masks* m, uint32_t from, uint32_t end, bool* closed)
{
    // close bits sit on the '/' of "*/"; that '/' must be at from+1 or later.
    const uint32_t c = mask_next(m->close, from + 1u, end);
    *closed = c < end;
    return c < end ? c + 1u : end;
}

// Lexes one L-line from pos in code state, driven by the special-byte mask. Returns the offset after its
// newline. *state is S_COMMENT when the range ends inside a block comment (the L-line is then unfinished).
static uint32_t scan_lline_tail(const uint8_t* d, const Masks* m, uint32_t pos, uint32_t end, uint32_t* state, bool* plain)
{
    uint32_t result = end;
    bool done = false;
    uint32_t lo = pos; // a pair's first byte must be at or after this: the byte before it ended a comment or a literal
    *state = S_CODE;
    while (!done)
    {
        const uint32_t s = mask_next(m->sp, pos, end);
        if (s >= end)
        {
            done = true;
        }
        else
        {
            const uint8_t c = d[s];
            if ((c == '*' || c == '/') && s <= lo)
            {
                pos = s + 1u;
            }
            else if (c == '\n')
            {
                result = s + 1u;
                done = true;
            }
            else if (c == '\\')
            {
                // A splice continues the L-line; any other backslash in code is an ordinary byte.
                if (s + 1u < end && d[s + 1u] == '\n')
                {
                    pos = s + 2u;
                    *plain = false;
                }
                else if (s + 2u < end && d[s + 1u] == '\r' && d[s + 2u] == '\n')
                {
                    pos = s + 3u;
                    *plain = false;
                }
                else
                {
                    pos = s + 1u;
                }
            }
            else if (c == '"' || c == '\'')
            {
                // A literal ends at its delimiter or at the L-line's newline; a backslash skips one byte or a splice.
                *plain = false;
                uint32_t q = s + 1u;
                bool in = true;
                while (in)
                {
                    const uint32_t t = mask_next(m->sp, q, end);
                    if (t >= end)
                    {
                        pos = end;
                        in = false;
                    }
                    else if (d[t] == c)
                    {
                        pos = t + 1u;
                        lo = pos;
                        in = false;
                    }
                    else if (d[t] == '\n')
                    {
                        pos = t; // the newline ends the L-line in the outer loop
                        in = false;
                    }
                    else if (d[t] == '\\')
                    {
                        if (t + 2u < end && d[t + 1u] == '\r' && d[t + 2u] == '\n')
                        {
                            q = t + 3u;
                        }
                        else
                        {
                            q = t + 2u;
                        }
                    }
                    else
                    {
                        q = t + 1u;
                    }
                }
            }
            else if (c == '*')
            {
                // "/*": the bit is on '*'.
                *plain = false;
                bool closed;
                pos = skip_block_comment(m, s + 1u, end, &closed);
                lo = pos;
                if (!closed)
                {
                    *state = S_COMMENT;
                    done = true;
                }
            }
            else
            {
                // "//": the bit is on the second '/'. The comment runs to the L-line's newline, through splices.
                *plain = false;
                uint32_t q = s + 1u;
                bool in = true;
                while (in)
                {
                    const uint32_t t = mask_next(m->nl, q, end);
                    if (t >= end)
                    {
                        pos = end;
                        in = false;
                        done = true;
                    }
                    else if ((t >= 1u && d[t - 1u] == '\\') || (t >= 2u && d[t - 1u] == '\r' && d[t - 2u] == '\\'))
                    {
                        q = t + 1u;
                    }
                    else
                    {
                        result = t + 1u;
                        in = false;
                        done = true;
                    }
                }
            }
        }
    }
    return result;
}

// From pos, skips blanks, splices and block comments that precede an L-line's first token.
// Returns the token's offset; *state is S_COMMENT when the range ends inside a comment.
static uint32_t scan_lline_head(const uint8_t* d, const Masks* m, uint32_t pos, uint32_t end, uint32_t* state, bool* plain)
{
    bool done = false;
    *state = S_CODE;
    while (!done)
    {
        const uint32_t nbp = mask_next(m->nb, pos, end);
        const uint32_t nlp = mask_next(m->nl, pos, end);
        const uint32_t p = nbp < nlp ? nbp : nlp;
        if (p >= end)
        {
            pos = end;
            done = true;
        }
        else if (d[p] == '/' && p + 1u < end && d[p + 1u] == '*')
        {
            *plain = false;
            bool closed;
            pos = skip_block_comment(m, p + 2u, end, &closed);
            if (!closed)
            {
                *state = S_COMMENT;
                done = true;
            }
        }
        else if (d[p] == '\\' && p + 1u < end && d[p + 1u] == '\n')
        {
            *plain = false;
            pos = p + 2u;
        }
        else if (d[p] == '\\' && p + 2u < end && d[p + 1u] == '\r' && d[p + 2u] == '\n')
        {
            *plain = false;
            pos = p + 3u;
        }
        else
        {
            pos = p;
            done = true;
        }
    }
    return pos;
}

// Reads a directive whose '#' is at h: its keyword, then the rest of its L-line.
// Returns the offset after the L-line; *state as scan_lline_tail.
static uint32_t scan_directive(const uint8_t* d, const Masks* m, uint32_t lstart, uint32_t h, uint32_t end, uint32_t line, uint32_t* state, bool plain, Dir* out)
{
    uint32_t st = S_CODE;
    uint32_t k = h + 1u;
    if (k >= end || !is_ident_start(d[k]))
    {
        k = scan_lline_head(d, m, h + 1u, end, &st, &plain);
    }
    uint32_t kend = k;
    uint8_t kind = D_NULL;
    if (st == S_CODE && k < end && d[k] != '\n')
    {
        // The keyword. One cut by a splice is read as D_OTHER (the spine reports those).
        kend = k + ident_run(d + k);
        kend = kend > end ? end : kend;
        if (kend > k)
        {
            kind = dir_kind(d + k, kend - k);
        }
        else if (d[k] >= '0' && d[k] <= '9')
        {
            kind = D_LINE; // "# 12 "file"": a line marker
            kend = k;
        }
        else
        {
            kind = D_OTHER;
        }
    }
    uint32_t lend = end;
    if (st == S_CODE)
    {
        lend = scan_lline_tail(d, m, kend, end, &st, &plain);
    }
    // The name that follows the keyword, when blanks alone separate them and no splice can cut it.
    out->gid = 0;
    out->nlen = 0;
    if (kind == D_DEFINE || kind == D_UNDEF || kind == D_IFDEF || kind == D_IFNDEF || kind == D_ELIFDEF || kind == D_ELIFNDEF)
    {
        uint32_t i = kend;
        while (i < end && (d[i] == ' ' || d[i] == '\t'))
        {
            i += 1;
        }
        uint32_t j = i + ident_run(d + i);
        j = j > end ? end : j;
        if (j > i && j - i < 65536u && is_ident_start(d[i]) && d[j] != '\\')
        {
            out->gid = i;
            out->nlen = (uint16_t)(j - i);
        }
    }
    out->off = lstart;
    out->hash = h;
    out->arg = kend;
    out->end = lend;
    out->line = line;
    out->link = UINT32_MAX;
    out->depth = 0;
    out->kind = kind;
    out->simple = plain ? 1 : 0;
    *state = st;
    return lend;
}

// Scans [beg, end) of a file whose masks are built. beg is the byte after an unspliced newline, or 0.
static void scan_range(const uint8_t* d, const Masks* m, uint32_t beg, uint32_t end, uint32_t state_in, Scan* out)
{
    memset(out, 0, sizeof(*out));
    uint32_t pos = beg;
    uint32_t state = state_in;
    const uint32_t line_base = lines_before(m, beg);
    uint32_t line = 1;
    out->tail_end = beg;
    if (state == S_COMMENT)
    {
        // The comment's L-line: find its close, then finish the L-line. Whether what follows the comment is a
        // directive depends on what came before the comment, which this range cannot see.
        const uint32_t c = mask_next(m->close, pos, end);
        out->end_ctx = CTX_INHERIT;
        if (c >= end)
        {
            pos = end;
        }
        else
        {
            uint32_t st = S_CODE;
            bool plain = false;
            out->tail_closed = true;
            const uint32_t tok = scan_lline_head(d, m, c + 1u, end, &st, &plain);
            uint32_t t = end;
            if (st == S_COMMENT)
            {
                out->tail_blank = true;
            }
            else if (tok < end && d[tok] == '#')
            {
                const uint32_t ln = 1u + lines_before(m, tok) - lines_before(m, beg);
                Dir dd;
                t = scan_directive(d, m, beg, tok, end, ln, &st, false, &dd);
                out->tail_has_dir = true;
                out->tail_dir = dd;
            }
            else
            {
                out->tail_blank = tok >= end || d[tok] == '\n';
                t = scan_lline_tail(d, m, tok, end, &st, &plain);
            }
            out->tail_open = st == S_COMMENT;
            pos = st == S_CODE ? t : end;
            state = st;
        }
        out->tail_end = pos;
    }
    while (pos < end && state == S_CODE)
    {
        const uint32_t e = mask_next(m->ev, pos, end);
        if (e >= end)
        {
            pos = end;
        }
        else
        {
            // The physical line of the event starts an L-line: every earlier line ended in code state, unspliced.
            const uint32_t pnl = mask_prev(m->nl, e, pos);
            const uint32_t lstart = pnl == UINT32_MAX ? pos : pnl + 1u;
            out->event_lines += 1;
            bool plain = true;
            uint32_t st = S_CODE;
            // A '#' with blanks alone before it on its line needs no walk from the line's start.
            uint32_t tok = e;
            if (d[e] != '#' || mask_next(m->nb, lstart, e) < e)
            {
                tok = scan_lline_head(d, m, lstart, end, &st, &plain);
            }
            if (st == S_COMMENT)
            {
                state = S_COMMENT;
                pos = end;
                out->end_ctx = CTX_BLANK;
                out->end_lstart = lstart;
            }
            else if (tok < end && d[tok] == '#')
            {
                line = 1u + lines_before(m, tok) - line_base;
                Dir dd;
                pos = scan_directive(d, m, lstart, tok, end, line, &st, plain, &dd);
                vec_push(out->dirs, dd);
                state = st;
                out->end_ctx = CTX_DIR;
                out->end_lstart = lstart;
            }
            else
            {
                pos = scan_lline_tail(d, m, tok, end, &st, &plain);
                state = st;
                out->end_ctx = CTX_TEXT;
                out->end_lstart = lstart;
            }
        }
    }
    out->end_state = state;
    out->lines = lines_before(m, end) - line_base;
}

// Conditional links and depths over a whole file's directives. Unbalanced directives keep UINT32_MAX.
static void scan_link(DirVec* dirs)
{
    VEC(uint32_t) stack = {0};
    for (uint32_t i = 0; i < dirs->n; i += 1)
    {
        Dir* const d = &dirs->v[i];
        d->depth = (uint16_t)stack.n;
        switch (d->kind)
        {
            case D_IF:
            case D_IFDEF:
            case D_IFNDEF:
                vec_push(stack, i);
                break;
            case D_ELIF:
            case D_ELIFDEF:
            case D_ELIFNDEF:
            case D_ELSE:
                if (stack.n)
                {
                    d->depth = (uint16_t)(stack.n - 1u);
                    dirs->v[stack.v[stack.n - 1u]].link = i;
                    stack.v[stack.n - 1u] = i;
                }
                break;
            case D_ENDIF:
                if (stack.n)
                {
                    d->depth = (uint16_t)(stack.n - 1u);
                    dirs->v[stack.v[stack.n - 1u]].link = i;
                    stack.n -= 1;
                }
                break;
            default:
                break;
        }
    }
    vec_free(stack);
}

// The reference scanner: one byte at a time, no masks. Used only to check the digest (--verify-digest).
static void scan_reference(const uint8_t* d, uint32_t n, DirVec* out)
{
    uint32_t i = 0;
    uint32_t line = 1;
    while (i < n)
    {
        // One L-line.
        const uint32_t lstart = i;
        bool blank = true;
        bool is_dir = false;
        bool plain = true;
        Dir dd;
        memset(&dd, 0, sizeof(dd));
        bool ended = false;
        while (i < n && !ended)
        {
            const uint8_t c = d[i];
            if (c == '\n')
            {
                line += 1;
                i += 1;
                ended = true;
            }
            else if (c == '\\' && i + 1u < n && d[i + 1u] == '\n')
            {
                line += 1;
                i += 2;
                plain = false;
            }
            else if (c == '\\' && i + 2u < n && d[i + 1u] == '\r' && d[i + 2u] == '\n')
            {
                line += 1;
                i += 3;
                plain = false;
            }
            else if (c == '/' && i + 1u < n && d[i + 1u] == '*')
            {
                plain = false;
                i += 2;
                while (i < n && !(d[i] == '*' && i + 1u < n && d[i + 1u] == '/'))
                {
                    if (d[i] == '\n')
                    {
                        line += 1;
                    }
                    i += 1;
                }
                i = i < n ? i + 2u : n;
            }
            else if (c == '/' && i + 1u < n && d[i + 1u] == '/')
            {
                plain = false;
                i += 2;
                bool in = true;
                while (i < n && in)
                {
                    if (d[i] == '\\' && i + 1u < n && d[i + 1u] == '\n')
                    {
                        line += 1;
                        i += 2;
                    }
                    else if (d[i] == '\\' && i + 2u < n && d[i + 1u] == '\r' && d[i + 2u] == '\n')
                    {
                        line += 1;
                        i += 3;
                    }
                    else if (d[i] == '\n')
                    {
                        in = false;
                    }
                    else
                    {
                        i += 1;
                    }
                }
            }
            else if (c == '"' || c == '\'')
            {
                if (blank)
                {
                    blank = false;
                }
                plain = false;
                i += 1;
                bool in = true;
                while (i < n && in)
                {
                    if (d[i] == c)
                    {
                        i += 1;
                        in = false;
                    }
                    else if (d[i] == '\n')
                    {
                        in = false;
                    }
                    else if (d[i] == '\\' && i + 2u < n && d[i + 1u] == '\r' && d[i + 2u] == '\n')
                    {
                        line += 1;
                        i += 3;
                    }
                    else if (d[i] == '\\')
                    {
                        if (i + 1u < n && d[i + 1u] == '\n')
                        {
                            line += 1;
                        }
                        i += 2;
                    }
                    else
                    {
                        i += 1;
                    }
                }
                if (i > n)
                {
                    i = n;
                }
            }
            else if (c <= 0x20)
            {
                i += 1;
            }
            else if (blank && c == '#')
            {
                blank = false;
                is_dir = true;
                dd.off = lstart;
                dd.hash = i;
                dd.line = line;
                i += 1;
                // The keyword, after blanks, splices and comments: found below by rescanning from here.
                uint32_t k = i;
                bool head = true;
                uint32_t kl = line;
                while (k < n && head)
                {
                    if (d[k] == '\\' && k + 1u < n && d[k + 1u] == '\n')
                    {
                        k += 2;
                        kl += 1;
                        plain = false;
                    }
                    else if (d[k] == '\\' && k + 2u < n && d[k + 1u] == '\r' && d[k + 2u] == '\n')
                    {
                        k += 3;
                        kl += 1;
                        plain = false;
                    }
                    else if (d[k] == '/' && k + 1u < n && d[k + 1u] == '*')
                    {
                        plain = false;
                        k += 2;
                        while (k < n && !(d[k] == '*' && k + 1u < n && d[k + 1u] == '/'))
                        {
                            if (d[k] == '\n')
                            {
                                kl += 1;
                            }
                            k += 1;
                        }
                        k = k < n ? k + 2u : n;
                    }
                    else if (d[k] != '\n' && d[k] <= 0x20)
                    {
                        k += 1;
                    }
                    else
                    {
                        head = false;
                    }
                }
                uint32_t kend = k;
                dd.kind = D_NULL;
                if (k < n && d[k] != '\n')
                {
                    while (kend < n && is_ident_cont(d[kend]))
                    {
                        kend += 1;
                    }
                    if (kend > k)
                    {
                        dd.kind = dir_kind(d + k, kend - k);
                    }
                    else if (d[k] >= '0' && d[k] <= '9')
                    {
                        dd.kind = D_LINE;
                    }
                    else
                    {
                        dd.kind = D_OTHER;
                    }
                }
                dd.arg = kend;
                line = kl;
                i = kend;
            }
            else
            {
                blank = false;
                i += 1;
            }
        }
        if (is_dir)
        {
            dd.end = i;
            dd.link = UINT32_MAX;
            dd.simple = plain ? 1 : 0;
            dd.gid = 0;
            dd.nlen = 0;
            vec_push(*out, dd);
        }
    }
}

// ---------------------------------------------------------------------------------------------------------
// Files and include search
// ---------------------------------------------------------------------------------------------------------

typedef struct File File;
struct File
{
    char* path;
    uint8_t* data;
    uint32_t size;
    uint32_t id;
    int32_t found_idx; // index in the search list, or -1
    uint32_t dir_len;  // length of the directory prefix of path, with its '/'
    dev_t dev;
    ino_t ino;
    DirVec dirs;
    uint32_t lines;
    uint64_t event_lines;
    uint64_t* run_active; // one bit a text run (dirs.n + 1): active in some instance
    uint32_t instances;
    bool once;
    bool digested;
    uint32_t maxdepth;     // deepest conditional nesting
    bool closure_seen;
    struct TokCache* cache; // directive operands, tokenized on first need: a function of the file's bytes alone
};

typedef VEC(File*) FileVec;
static FileVec g_files;

typedef struct
{
    char* path;
} SearchDir;
static VEC(SearchDir) g_search; // -I..., then -isystem..., then the defaults
static bool g_verbose;

static uint64_t g_digest_bytes, g_digest_files;

static void digest_names(const uint8_t* d, DirVec* dirs);

static void file_digest(File* f)
{
    if (!f->digested)
    {
        Masks m;
        masks_build(f->data, f->size, &m);
        Scan sc;
        scan_range(f->data, &m, 0, f->size, S_CODE, &sc);
        scan_link(&sc.dirs);
        digest_names(f->data, &sc.dirs);
        f->dirs = sc.dirs;
        f->lines = sc.lines;
        f->event_lines = sc.event_lines;
        for (uint32_t i = 0; i < f->dirs.n; i += 1)
        {
            f->maxdepth = f->dirs.v[i].depth > f->maxdepth ? f->dirs.v[i].depth : f->maxdepth;
        }
        masks_free(&m);
        f->run_active = calloc((f->dirs.n + 1u + 63u) / 64u + 1u, 8);
        f->digested = true;
        g_digest_bytes += f->size;
        g_digest_files += 1;
    }
}

static File* file_open(const char* path, int32_t found_idx)
{
    File* result = NULL;
    const int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd >= 0)
    {
        struct stat st;
        if (fstat(fd, &st) == 0 && S_ISREG(st.st_mode))
        {
            for (uint32_t i = 0; i < g_files.n && !result; i += 1)
            {
                if (g_files.v[i]->dev == st.st_dev && g_files.v[i]->ino == st.st_ino)
                {
                    result = g_files.v[i];
                }
            }
            if (!result)
            {
                File* f = calloc(1, sizeof(File));
                f->size = (uint32_t)st.st_size;
                f->data = xmalloc((size_t)f->size + 192u);
                size_t got = 0;
                while (got < f->size)
                {
                    const ssize_t r = read(fd, f->data + got, f->size - got);
                    if (r <= 0)
                    {
                        die("read %s: %s", path, strerror(errno));
                    }
                    got += (size_t)r;
                }
                memset(f->data + f->size, 0, 192);
                f->path = strdup(path);
                const char* slash = strrchr(path, '/');
                f->dir_len = slash ? (uint32_t)(slash - path) + 1u : 0u;
                f->dev = st.st_dev;
                f->ino = st.st_ino;
                f->id = g_files.n;
                f->found_idx = found_idx;
                vec_push(g_files, f);
                result = f;
            }
        }
        close(fd);
    }
    return result;
}

// Resolution cache: (includer directory or search start, spelling) -> file.
typedef struct
{
    uint64_t key;
    File* f;
    bool used;
} ResEnt;
static ResEnt* g_res;
static uint32_t g_res_cap, g_res_n;

static File** res_slot(uint64_t key, bool* found)
{
    if (g_res_n * 2u >= g_res_cap)
    {
        const uint32_t ncap = g_res_cap ? g_res_cap * 2u : 1024u;
        ResEnt* nt = calloc(ncap, sizeof(ResEnt));
        for (uint32_t i = 0; i < g_res_cap; i += 1)
        {
            if (g_res[i].used)
            {
                uint32_t s = (uint32_t)g_res[i].key & (ncap - 1u);
                while (nt[s].used)
                {
                    s = (s + 1u) & (ncap - 1u);
                }
                nt[s] = g_res[i];
            }
        }
        free(g_res);
        g_res = nt;
        g_res_cap = ncap;
    }
    uint32_t s = (uint32_t)key & (g_res_cap - 1u);
    while (g_res[s].used && g_res[s].key != key)
    {
        s = (s + 1u) & (g_res_cap - 1u);
    }
    *found = g_res[s].used;
    if (!g_res[s].used)
    {
        g_res[s].used = true;
        g_res[s].key = key;
        g_res[s].f = NULL;
        g_res_n += 1;
    }
    return &g_res[s].f;
}

static uint64_t g_resolve_calls, g_resolve_misses;

static File* resolve_include(const File* from, const uint8_t* name, uint32_t len, bool angle, bool next)
{
    g_resolve_calls += 1;
    File* result = NULL;
    char buf[4096];
    if (len == 0 || len > 2000)
    {
        result = NULL;
    }
    else if (name[0] == '/')
    {
        memcpy(buf, name, len);
        buf[len] = 0;
        result = file_open(buf, -1);
    }
    else
    {
        uint32_t start = 0;
        bool try_local = !angle;
        if (next && from->found_idx >= 0)
        {
            start = (uint32_t)from->found_idx + 1u;
            try_local = false;
        }
        const uint64_t key = mix64(hash_bytes(name, len) ^ ((uint64_t)from->id << 20) ^ ((uint64_t)start << 2) ^ (try_local ? 1u : 0u) ^ (angle ? 2u : 0u));
        bool found;
        File** slot = res_slot(key, &found);
        if (found)
        {
            result = *slot;
        }
        else
        {
            g_resolve_misses += 1;
            if (try_local && from->dir_len + len < sizeof(buf))
            {
                memcpy(buf, from->path, from->dir_len);
                memcpy(buf + from->dir_len, name, len);
                buf[from->dir_len + len] = 0;
                result = file_open(buf, from->found_idx);
            }
            for (uint32_t i = start; i < g_search.n && !result; i += 1)
            {
                const int k = snprintf(buf, sizeof(buf), "%s/%.*s", g_search.v[i].path, (int)len, (const char*)name);
                if (k > 0 && (size_t)k < sizeof(buf))
                {
                    result = file_open(buf, (int32_t)i);
                    if (result && result->found_idx < 0)
                    {
                        result->found_idx = (int32_t)i;
                    }
                }
            }
            // res_slot may have moved the table: look the slot up again.
            slot = res_slot(key, &found);
            *slot = result;
        }
    }
    return result;
}

// ---------------------------------------------------------------------------------------------------------
// Tokens, names, macros
// ---------------------------------------------------------------------------------------------------------

enum
{
    T_EOF = 0,
    T_IDENT,
    T_NUM,
    T_CHAR,
    T_STR,
    T_PUNCT,
    T_HASH,
    T_PASTE,
    T_PARAM,
    T_PLACE,
    T_OTHER
};

enum
{
    F_SPACE = 1,
    F_NOEXP = 2
};

enum
{
    P_SHL = 256,
    P_SHR,
    P_LE,
    P_GE,
    P_EQ,
    P_NE,
    P_ANDAND,
    P_OROR,
    P_ELLIPSIS,
    P_MISC
};

typedef struct
{
    const uint8_t* p;
    uint32_t len;
    uint32_t name; // T_IDENT: name id; T_PARAM: parameter index
    uint16_t pk;   // T_PUNCT: the byte, or a P_ code
    uint8_t kind;
    uint8_t flags;
} Tok;

typedef VEC(Tok) TokVec;

enum
{
    BI_NONE = 0,
    BI_DEFINED,
    BI_LINE,
    BI_FILE,
    BI_COUNTER,
    BI_INCLUDE_LEVEL,
    BI_DATE,
    BI_TIME,
    BI_HAS_INCLUDE,
    BI_HAS_INCLUDE_NEXT,
    BI_HAS_QUERY,
    BI_VA_ARGS
};

typedef struct
{
    const uint8_t* s;
    uint32_t len;
    uint64_t h;
    int32_t mac;          // index of the current definition, or -1
    uint32_t nver;        // writes that changed the state
    uint32_t last_write;  // seq of the last #define/#undef of the name, benign or not
    uint32_t last_change; // seq of the last write that changed the state
    uint32_t hist;        // index + 1 of the name's newest Write
    uint32_t wlevel;      // round of the last write
    uint32_t visit;
    uint32_t occ_cur, occ_nonfinal, occ_macro, occ_nonmacro; // text occurrences
    uint32_t push_head;                                      // index + 1 into pushes
    uint8_t builtin;
    uint8_t active;
    uint8_t ever_macro;
    uint8_t used_text;
    uint8_t used_cond;
    uint8_t reach;
} Name;

typedef struct
{
    uint32_t name;
    uint32_t seq;
    Tok* body;
    uint32_t nbody;
    uint64_t hash;
    uint32_t* clo; // names the flattened expansion consults (the macro's own name first)
    uint32_t nclo;
    uint32_t clo_seq; // when clo was built; 0: never
    uint8_t clo_counter, clo_pragma; // the expansion can reach __COUNTER__, _Pragma
    int32_t depth;    // longest reference chain below; -1 unknown, -2 on the stack
    uint32_t* params;
    uint16_t nparams;
    bool funlike, variadic;
    bool lazy; // body not parsed yet: file and dir say where it is
    const File* lazy_file;
    const Dir* lazy_dir;
    uint32_t text_uses;
} Macro;

typedef struct
{
    uint32_t seq;
    uint32_t prev; // index + 1 of the name's previous Write
    uint64_t fact; // definition hash, 0 when undefined
} Write;

enum
{
    R_DEFTEST = 0, // defined X, #ifdef X: the fact is definedness
    R_VALUE = 1,   // the name was expanded or is a function-like macro left alone: the fact is its definition
    R_NOTMACRO = 2, // the name is not a macro and evaluated as itself
    R_ONCE = 3      // an include asked whether a file was marked #pragma once: name is the file's id
};

typedef struct
{
    uint32_t seq;
    uint32_t name;
    uint32_t w; // last_write of the name when read
    uint8_t kind;
    uint64_t fact;
} Read;

typedef struct
{
    uint32_t seq;
    uint8_t kind; // directive kind
    uint8_t is_cond;
    uint8_t depth; // include depth
} Event;

typedef struct
{
    File* f;
    uint32_t enter_seq;
    uint32_t parent; // instance index, UINT32_MAX for roots
    uint64_t e_hash;
    uint32_t e_reads;
    uint32_t events_incl; // at entry: the counter's value; at exit: the difference
    uint32_t writes_incl;
    uint32_t runs_incl;
    uint32_t insts_incl;
    uint32_t e_distinct;
    VEC(uint64_t) e_set;
    int32_t line_delta;
    bool hit_tu, hit_batch;
} Inst;

typedef struct
{
    uint32_t name;
    int32_t mac;
    uint32_t prev;
} Push;

typedef struct Ctx Ctx;
struct Ctx
{
    Arena arena;
    uint32_t gen; // which unit this is: see gmap
    Name* names;
    uint32_t nnames, names_cap;
    uint64_t* name_ht;
    uint32_t name_ht_cap;
    VEC(Macro) macros;
    VEC(Write) writes;
    VEC(Read) reads;
    VEC(Event) events;
    VEC(Inst) insts;
    VEC(uint32_t) stack; // instance indices
    VEC(Push) pushes;
    uint32_t seq;
    uint32_t n_events, n_writes;
    uint32_t* once_seq; // by file id: when the file was marked #pragma once; 0: not
    uint32_t once_cap;
    VEC(uint32_t) bound_off; // main-file directives interpreted: offset and seq
    VEC(uint32_t) bound_seq;
    uint32_t counter;
    uint32_t counter_write;
    uint32_t n_defined, n_va_args;
    uint32_t visit_gen;
    bool census;
    bool failed;
    File* main_file;
    uint32_t main_off;
    uint32_t cur_line;
    File* cur_file;
    // rounds
    uint32_t read_level;
    uint32_t cur_level;
    uint32_t level_hist[64];
    uint32_t level_max;
    // counts
    uint64_t n_dir[D_KINDS];
    uint64_t n_cond_eval, n_cond_simple, n_cond_true;
    uint64_t n_define_benign, n_undef_noop, n_errors, n_unsupported, n_has_unknown;
    uint64_t n_include_macro, n_once_skip, n_push_pop, n_counter_if, n_counter_text, n_pragma_op_text;
    uint64_t bytes_active_text, bytes_active_dir, bytes_entered;
    uint64_t runs_active;
    // text side
    uint64_t t_idents, t_macro_uses, t_obj_uses, t_fun_uses, t_fun_noparen, t_span_calls, t_pending_end, t_dyn_uses;
    uint64_t t_templates, t_reval_fail, t_clo_sum, t_clo_max;
    uint64_t t_depth_hist[16];
    uint64_t t_uses_counter, t_uses_pragma;
};

static void* ctx_alloc(Ctx* c, size_t n)
{
    return arena_alloc(&c->arena, n);
}

static uint32_t g_name_ht_hint = 4096; // a unit's table starts at the largest size an earlier unit needed

static uint32_t name_intern_h(Ctx* c, const uint8_t* s, uint32_t len, uint64_t h)
{
    // A slot holds the id and the hash's high half, so that a probe reads a Name only when it is the one sought.
    if ((c->nnames + 1u) * 2u > c->name_ht_cap)
    {
        const uint32_t ncap = c->name_ht_cap ? c->name_ht_cap * 2u : g_name_ht_hint;
        uint64_t* nt = calloc(ncap, sizeof(uint64_t));
        for (uint32_t i = 1; i < c->nnames; i += 1)
        {
            uint32_t sl = (uint32_t)c->names[i].h & (ncap - 1u);
            while (nt[sl])
            {
                sl = (sl + 1u) & (ncap - 1u);
            }
            nt[sl] = (c->names[i].h & UINT64_C(0xffffffff00000000)) | i;
        }
        free(c->name_ht);
        c->name_ht = nt;
        c->name_ht_cap = ncap;
        g_name_ht_hint = ncap > g_name_ht_hint ? ncap : g_name_ht_hint;
    }
    uint32_t sl = (uint32_t)h & (c->name_ht_cap - 1u);
    uint32_t id = 0;
    while (c->name_ht[sl] && !id)
    {
        const uint64_t e = c->name_ht[sl];
        if ((e ^ h) >> 32 == 0 && c->names[(uint32_t)e].len == len && memcmp(c->names[(uint32_t)e].s, s, len) == 0)
        {
            id = (uint32_t)e;
        }
        else
        {
            sl = (sl + 1u) & (c->name_ht_cap - 1u);
        }
    }
    if (!id)
    {
        if (c->nnames == c->names_cap)
        {
            c->names_cap = c->names_cap ? c->names_cap * 2u : 4096u;
            c->names = xrealloc(c->names, sizeof(Name) * c->names_cap);
        }
        if (c->nnames == 0)
        {
            memset(&c->names[0], 0, sizeof(Name));
            c->names[0].mac = -1;
            c->nnames = 1;
        }
        id = c->nnames++;
        Name* nm = &c->names[id];
        memset(nm, 0, sizeof(*nm));
        uint8_t* copy = ctx_alloc(c, len + 1u);
        memcpy(copy, s, len);
        copy[len] = 0;
        nm->s = copy;
        nm->len = len;
        nm->h = h;
        nm->mac = -1;
        c->name_ht[sl] = (h & UINT64_C(0xffffffff00000000)) | id;
    }
    return id;
}

static uint32_t name_intern(Ctx* c, const uint8_t* s, uint32_t len)
{
    return name_intern_h(c, s, len, hash_bytes(s, len));
}

// Tokens cached in a file name their identifiers in g_gctx, which no unit owns. A unit maps such a name to its
// own id once (one probe, the hash kept), then by index.
static Ctx g_gctx;
typedef struct
{
    uint32_t gen, id;
} GMap;
static GMap* g_gmap;
static uint32_t g_gmap_cap;
static uint32_t g_tu_gen;

static inline uint32_t gmap(Ctx* c, uint32_t gid)
{
    if (gid >= g_gmap_cap)
    {
        const uint32_t ncap = gid + 1u > g_gmap_cap * 2u ? gid + 4096u : g_gmap_cap * 2u;
        g_gmap = xrealloc(g_gmap, sizeof(GMap) * ncap);
        memset(g_gmap + g_gmap_cap, 0, sizeof(GMap) * (ncap - g_gmap_cap));
        g_gmap_cap = ncap;
    }
    GMap* e = &g_gmap[gid];
    if (e->gen != c->gen)
    {
        const Name* g = &g_gctx.names[gid];
        e->id = name_intern_h(c, g->s, g->len, g->h);
        e->gen = c->gen;
    }
    return e->id;
}

static uint32_t name_cstr(Ctx* c, const char* s)
{
    return name_intern(c, (const uint8_t*)s, (uint32_t)strlen(s));
}

static inline bool tok_is(const Tok* t, uint16_t pk)
{
    return t->kind == T_PUNCT && t->pk == pk;
}

// Tokenizes text that has no comment and no splice.
static void tokenize(Ctx* c, const uint8_t* p, uint32_t n, TokVec* out)
{
    uint32_t i = 0;
    uint8_t space = 0;
    while (i < n)
    {
        const uint8_t ch = p[i];
        if (ch <= 0x20)
        {
            space = F_SPACE;
            i += 1;
        }
        else
        {
            Tok t;
            memset(&t, 0, sizeof(t));
            t.p = p + i;
            t.flags = space;
            space = 0;
            uint32_t j = i;
            bool lit = false;
            if (is_ident_start(ch))
            {
                while (j < n && is_ident_cont(p[j]))
                {
                    j += 1;
                }
                // L"..", u8'..' and the like are one literal.
                if (j < n && (p[j] == '"' || p[j] == '\'') && ((j - i == 1 && (ch == 'L' || ch == 'u' || ch == 'U')) || (j - i == 2 && ch == 'u' && p[i + 1] == '8')))
                {
                    lit = true;
                }
                else
                {
                    t.kind = T_IDENT;
                    t.len = j - i;
                    t.name = name_intern(c, p + i, j - i);
                }
            }
            if (lit || ch == '"' || ch == '\'')
            {
                const uint8_t q = p[j];
                uint32_t k = j + 1;
                while (k < n && p[k] != q)
                {
                    k += (p[k] == '\\' && k + 1 < n) ? 2u : 1u;
                }
                if (k < n)
                {
                    t.kind = q == '"' ? T_STR : T_CHAR;
                    j = k + 1;
                }
                else
                {
                    t.kind = T_OTHER;
                    j = n;
                }
                t.len = j - i;
            }
            else if (t.kind == T_IDENT)
            {
            }
            else if ((ch >= '0' && ch <= '9') || (ch == '.' && i + 1 < n && p[i + 1] >= '0' && p[i + 1] <= '9'))
            {
                j = i + 1;
                while (j < n)
                {
                    const uint8_t x = p[j];
                    if ((x == '+' || x == '-') && (p[j - 1] == 'e' || p[j - 1] == 'E' || p[j - 1] == 'p' || p[j - 1] == 'P'))
                    {
                        j += 1;
                    }
                    else if (is_ident_cont(x) || x == '.')
                    {
                        j += 1;
                    }
                    else
                    {
                        break;
                    }
                }
                t.kind = T_NUM;
                t.len = j - i;
            }
            else
            {
                static const struct
                {
                    const char* s;
                    uint16_t pk;
                    uint8_t kind;
                } ops[] = {{"%:%:", 0, T_PASTE}, {"...", P_ELLIPSIS, T_PUNCT}, {"<<=", P_MISC, T_PUNCT}, {">>=", P_MISC, T_PUNCT}, {"##", 0, T_PASTE},
                           {"%:", 0, T_HASH}, {"<<", P_SHL, T_PUNCT}, {">>", P_SHR, T_PUNCT}, {"<=", P_LE, T_PUNCT}, {">=", P_GE, T_PUNCT},
                           {"==", P_EQ, T_PUNCT}, {"!=", P_NE, T_PUNCT}, {"&&", P_ANDAND, T_PUNCT}, {"||", P_OROR, T_PUNCT}, {"->", P_MISC, T_PUNCT},
                           {"++", P_MISC, T_PUNCT}, {"--", P_MISC, T_PUNCT}, {"+=", P_MISC, T_PUNCT}, {"-=", P_MISC, T_PUNCT}, {"*=", P_MISC, T_PUNCT},
                           {"/=", P_MISC, T_PUNCT}, {"%=", P_MISC, T_PUNCT}, {"&=", P_MISC, T_PUNCT}, {"|=", P_MISC, T_PUNCT}, {"^=", P_MISC, T_PUNCT},
                           {"<:", '[', T_PUNCT}, {":>", ']', T_PUNCT}, {"<%", '{', T_PUNCT}, {"%>", '}', T_PUNCT}};
                bool matched = false;
                for (size_t o = 0; o < sizeof(ops) / sizeof(ops[0]) && !matched; o += 1)
                {
                    const uint32_t ol = (uint32_t)strlen(ops[o].s);
                    if (i + ol <= n && memcmp(p + i, ops[o].s, ol) == 0)
                    {
                        t.kind = ops[o].kind;
                        t.pk = ops[o].pk;
                        t.len = ol;
                        j = i + ol;
                        matched = true;
                    }
                }
                if (!matched)
                {
                    if (ch == '#')
                    {
                        t.kind = T_HASH;
                    }
                    else
                    {
                        t.kind = T_PUNCT;
                        t.pk = ch;
                    }
                    t.len = 1;
                    j = i + 1;
                }
            }
            vec_push(*out, t);
            i = j;
        }
    }
}

// A directive's operand with splices removed and comments turned into one space.
static const uint8_t* clean_range(Ctx* c, const uint8_t* d, uint32_t a, uint32_t b, uint32_t* out_len)
{
    uint8_t* o = ctx_alloc(c, (size_t)(b - a) + 2u);
    uint32_t n = 0;
    uint32_t i = a;
    while (i < b)
    {
        const uint8_t ch = d[i];
        if (ch == '\\' && i + 1 < b && d[i + 1] == '\n')
        {
            i += 2;
        }
        else if (ch == '\\' && i + 2 < b && d[i + 1] == '\r' && d[i + 2] == '\n')
        {
            i += 3;
        }
        else if (ch == '/' && i + 1 < b && d[i + 1] == '*')
        {
            i += 2;
            while (i < b && !(d[i] == '*' && i + 1 < b && d[i + 1] == '/'))
            {
                i += 1;
            }
            i = i < b ? i + 2 : b;
            o[n++] = ' ';
        }
        else if (ch == '/' && i + 1 < b && d[i + 1] == '/')
        {
            i = b;
        }
        else if (ch == '"' || ch == '\'')
        {
            o[n++] = ch;
            i += 1;
            bool in = true;
            while (i < b && in)
            {
                if (d[i] == '\\' && i + 1 < b && d[i + 1] == '\n')
                {
                    i += 2;
                }
                else if (d[i] == '\\' && i + 2 < b && d[i + 1] == '\r' && d[i + 2] == '\n')
                {
                    i += 3;
                }
                else if (d[i] == '\\' && i + 1 < b)
                {
                    o[n++] = d[i];
                    o[n++] = d[i + 1];
                    i += 2;
                }
                else if (d[i] == ch)
                {
                    o[n++] = ch;
                    i += 1;
                    in = false;
                }
                else if (d[i] == '\n')
                {
                    in = false;
                }
                else
                {
                    o[n++] = d[i];
                    i += 1;
                }
            }
        }
        else if (ch == '\n' || ch == '\r')
        {
            o[n++] = ' ';
            i += 1;
        }
        else
        {
            o[n++] = ch;
            i += 1;
        }
    }
    o[n] = 0;
    *out_len = n;
    return o;
}

typedef struct TokCache
{
    TokVec toks;
    uint32_t* off; // a directive: where its operand tokens start in toks; UINT32_MAX until first needed
    uint32_t* n;
} TokCache;

static TokCache* file_cache(const File* f)
{
    File* w = (File*)(uintptr_t)f;
    if (!w->cache)
    {
        TokCache* tc = calloc(1, sizeof(TokCache));
        tc->off = xmalloc(sizeof(uint32_t) * (f->dirs.n + 1u));
        tc->n = calloc(f->dirs.n + 1u, sizeof(uint32_t));
        memset(tc->off, 0xff, sizeof(uint32_t) * (f->dirs.n + 1u));
        w->cache = tc;
    }
    return w->cache;
}

static void dir_tokens(Ctx* c, const File* f, const Dir* d, TokVec* out)
{
    TokCache* tc = file_cache(f);
    const uint32_t di = (uint32_t)(d - f->dirs.v);
    if (tc->off[di] == UINT32_MAX)
    {
        const uint32_t a = d->arg;
        const uint32_t b = d->end;
        TokVec t = {0};
        if (d->simple)
        {
            tokenize(&g_gctx, f->data + a, b - a, &t);
        }
        else
        {
            uint32_t n;
            const uint8_t* p = clean_range(&g_gctx, f->data, a, b, &n);
            tokenize(&g_gctx, p, n, &t);
        }
        tc->off[di] = tc->toks.n;
        tc->n[di] = t.n;
        for (uint32_t i = 0; i < t.n; i += 1)
        {
            vec_push(tc->toks, t.v[i]);
        }
        vec_free(t);
    }
    const Tok* src = tc->toks.v + tc->off[di];
    const uint32_t n = tc->n[di];
    for (uint32_t i = 0; i < n; i += 1)
    {
        Tok t = src[i];
        if (t.kind == T_IDENT)
        {
            t.name = gmap(c, t.name);
        }
        vec_push(*out, t);
    }
}

// The digest's names become ids once a file's table is built: the spine then reads no byte of the file for them.
static void digest_names(const uint8_t* d, DirVec* dirs)
{
    for (uint32_t i = 0; i < dirs->n; i += 1)
    {
        Dir* x = &dirs->v[i];
        if (x->nlen)
        {
            x->gid = name_intern(&g_gctx, d + x->gid, x->nlen);
        }
    }
}

static inline uint32_t dir_name_fast(Ctx* c, const Dir* d)
{
    return d->gid ? gmap(c, d->gid) : 0;
}

static Tok* toks_keep(Ctx* c, const Tok* t, uint32_t n)
{
    Tok* o = ctx_alloc(c, sizeof(Tok) * (n + 1u));
    if (n)
    {
        memcpy(o, t, sizeof(Tok) * n);
    }
    return o;
}

// ---------------------------------------------------------------------------------------------------------
// Reads and writes of macro state
// ---------------------------------------------------------------------------------------------------------

static uint64_t name_fact(const Ctx* c, uint32_t name, uint8_t kind)
{
    const Name* nm = &c->names[name];
    uint64_t f = 0;
    if (kind == R_DEFTEST)
    {
        f = (nm->mac >= 0 || nm->builtin) ? 1u : 0u;
    }
    else if (nm->mac >= 0)
    {
        f = c->macros.v[nm->mac].hash;
    }
    return f;
}

static void note_read_raw(Ctx* c, uint64_t key, uint32_t w, uint32_t wlevel)
{
    if (wlevel > c->read_level)
    {
        c->read_level = wlevel;
    }
    for (uint32_t k = c->stack.n; k > 0; k -= 1)
    {
        Inst* in = &c->insts.v[c->stack.v[k - 1u]];
        if (in->enter_seq > w)
        {
            in->e_hash = mix64(in->e_hash + key);
            in->e_reads += 1;
            if (in->e_set.n < 8192u)
            {
                vec_push(in->e_set, key);
            }
        }
        else
        {
            break;
        }
    }
}

static void note_read(Ctx* c, uint32_t name, uint8_t kind)
{
    if (c->census)
    {
        const Name* nm = &c->names[name];
        Read r;
        r.seq = c->seq;
        r.name = name;
        r.w = nm->last_write;
        r.kind = kind;
        r.fact = name_fact(c, name, kind);
        vec_push(c->reads, r);
        note_read_raw(c, mix64(nm->h ^ ((uint64_t)kind << 60)) ^ r.fact, r.w, nm->wlevel);
        c->names[name].used_cond = 1;
    }
}

static void note_write(Ctx* c, uint32_t name, int32_t mac, bool changed)
{
    Name* nm = &c->names[name];
    nm->mac = mac;
    nm->last_write = c->seq;
    nm->wlevel = c->cur_level;
    if (changed)
    {
        nm->nver += 1;
        nm->last_change = c->seq;
        if (mac >= 0)
        {
            nm->ever_macro = 1;
        }
        if (c->census)
        {
            // Text occurrences so far saw an earlier version.
            nm->occ_nonfinal += nm->occ_cur;
            nm->occ_cur = 0;
            Write w;
            w.seq = c->seq;
            w.prev = nm->hist;
            w.fact = mac >= 0 ? c->macros.v[mac].hash : 0;
            vec_push(c->writes, w);
            nm->hist = c->writes.n;
        }
    }
    c->n_writes += 1;
}

// The name's definition hash just before seq s (0: undefined).
static uint64_t fact_before(const Ctx* c, uint32_t name, uint32_t s)
{
    uint32_t h = c->names[name].hist;
    uint64_t f = 0;
    bool found = false;
    while (h && !found)
    {
        const Write* w = &c->writes.v[h - 1u];
        if (w->seq < s)
        {
            f = w->fact;
            found = true;
        }
        else
        {
            h = w->prev;
        }
    }
    return f;
}

// ---------------------------------------------------------------------------------------------------------
// #define
// ---------------------------------------------------------------------------------------------------------

static void spine_error(Ctx* c, const char* fmt, ...)
{
    c->n_errors += 1;
    if (g_verbose)
    {
        va_list ap;
        va_start(ap, fmt);
        fprintf(stderr, "%s:%u: ", c->cur_file ? c->cur_file->path : "?", c->cur_line);
        vfprintf(stderr, fmt, ap);
        fprintf(stderr, "\n");
        va_end(ap);
    }
}

// Parses "name[(params)] body" into m. False when the directive is malformed.
static bool macro_parse(Ctx* c, const Tok* t, uint32_t n, Macro* m)
{
    bool ok = n > 0 && t[0].kind == T_IDENT;
    if (!ok)
    {
        spine_error(c, "#define without a name");
    }
    else
    {
        m->name = t[0].name;
        m->depth = -1;
        m->funlike = false;
        m->variadic = false;
        m->nparams = 0;
        uint32_t i = 1;
        uint32_t params[256];
        if (n > 1 && tok_is(&t[1], '(') && !(t[1].flags & F_SPACE))
        {
            m->funlike = true;
            i = 2;
            bool closed = false;
            while (i < n && !closed && ok)
            {
                if (tok_is(&t[i], ')'))
                {
                    closed = true;
                    i += 1;
                }
                else if (tok_is(&t[i], P_ELLIPSIS))
                {
                    m->variadic = true;
                    params[m->nparams++] = c->n_va_args;
                    i += 1;
                }
                else if (t[i].kind == T_IDENT && m->nparams < 255)
                {
                    params[m->nparams++] = t[i].name;
                    i += 1;
                    if (i < n && tok_is(&t[i], P_ELLIPSIS))
                    {
                        m->variadic = true; // GNU "args..."
                        i += 1;
                    }
                }
                else if (tok_is(&t[i], ','))
                {
                    i += 1;
                }
                else
                {
                    ok = false;
                }
            }
            if (!closed)
            {
                ok = false;
            }
        }
        if (!ok)
        {
            spine_error(c, "bad parameter list in #define");
        }
        else
        {
            m->nbody = n - i;
            m->body = toks_keep(c, t + i, m->nbody);
            m->params = ctx_alloc(c, sizeof(uint32_t) * (m->nparams + 1u));
            memcpy(m->params, params, sizeof(uint32_t) * m->nparams);
            uint64_t h = mix64(c->names[m->name].h ^ (m->funlike ? 0x1234567u : 0u) ^ ((uint64_t)m->nparams << 32) ^ (m->variadic ? 0x9999u : 0u));
            for (uint32_t k = 0; k < m->nbody; k += 1)
            {
                Tok* b = &m->body[k];
                if (k == 0)
                {
                    b->flags &= (uint8_t)~F_SPACE;
                }
                if (b->kind == T_IDENT && m->funlike)
                {
                    for (uint32_t q = 0; q < m->nparams; q += 1)
                    {
                        if (params[q] == b->name)
                        {
                            b->kind = T_PARAM;
                            b->name = q;
                        }
                    }
                }
                if (b->kind == T_PARAM)
                {
                    h = mix64(h + 0x51ed270bu + b->name * 131u + b->flags + hash_bytes(b->p, b->len)); // spelling too: 6.10.3p2
                }
                else
                {
                    h = mix64(h + hash_bytes(b->p, b->len) + b->kind * 7u + (b->flags & F_SPACE));
                }
            }
            m->hash = h | 1u;
        }
    }
    return ok;
}

static void do_define(Ctx* c, const Tok* t, uint32_t n)
{
    Macro m;
    memset(&m, 0, sizeof(m));
    m.seq = c->seq;
    if (macro_parse(c, t, n, &m))
    {
        Name* nm = &c->names[m.name];
        if (nm->builtin && nm->builtin != BI_VA_ARGS)
        {
            spine_error(c, "#define of a builtin name");
        }
        else if (nm->mac >= 0 && !c->macros.v[nm->mac].lazy && c->macros.v[nm->mac].hash == m.hash)
        {
            c->n_define_benign += 1;
            note_write(c, m.name, nm->mac, false);
        }
        else
        {
            vec_push(c->macros, m);
            note_write(c, m.name, (int32_t)c->macros.n - 1, true);
        }
    }
}

// Without the census a simple #define records its name and where its body is; the body is parsed when a
// conditional first expands it.
static bool do_define_lazy(Ctx* c, const File* f, const Dir* d)
{
    bool done = false;
    const uint32_t id = dir_name_fast(c, d);
    if (id && !c->names[id].builtin)
    {
        Macro m;
        memset(&m, 0, sizeof(m));
        m.name = id;
        m.seq = c->seq;
        m.depth = -1;
        m.lazy = true;
        m.lazy_file = f;
        m.lazy_dir = d;
        m.hash = mix64(c->seq) | 1u;
        vec_push(c->macros, m);
        note_write(c, m.name, (int32_t)c->macros.n - 1, true);
        done = true;
    }
    return done;
}

static void macro_ready(Ctx* c, int32_t mi)
{
    if (c->macros.v[mi].lazy)
    {
        TokVec v = {0};
        dir_tokens(c, c->macros.v[mi].lazy_file, c->macros.v[mi].lazy_dir, &v);
        Macro m = c->macros.v[mi];
        m.lazy = false;
        if (!macro_parse(c, v.v, v.n, &m))
        {
            m.nbody = 0;
            m.funlike = false;
        }
        c->macros.v[mi] = m;
        vec_free(v);
    }
}

// ---------------------------------------------------------------------------------------------------------
// Expansion of #if and #include operands
// ---------------------------------------------------------------------------------------------------------

typedef struct
{
    const Tok* t;
    uint32_t n, i;
    int32_t name;
    bool barrier;
} ECtx;

typedef struct
{
    ECtx st[400];
    int sp;
    Ctx* c;
    bool in_if;
    const File* file;
} Exp;

static void ex_push(Exp* e, const Tok* t, uint32_t n, int32_t name, bool barrier)
{
    if (e->sp >= 399)
    {
        die("expansion too deep");
    }
    ECtx* x = &e->st[e->sp++];
    x->t = t;
    x->n = n;
    x->i = 0;
    x->name = name;
    x->barrier = barrier;
    if (name >= 0)
    {
        e->c->names[name].active += 1;
    }
}

static bool ex_get(Exp* e, Tok* out)
{
    bool got = false;
    bool stop = false;
    while (!got && !stop)
    {
        if (e->sp == 0)
        {
            stop = true;
        }
        else
        {
            ECtx* x = &e->st[e->sp - 1];
            if (x->i < x->n)
            {
                *out = x->t[x->i++];
                got = true;
            }
            else if (x->barrier)
            {
                stop = true;
            }
            else
            {
                if (x->name >= 0)
                {
                    e->c->names[x->name].active -= 1;
                }
                e->sp -= 1;
            }
        }
    }
    return got;
}

static bool ex_peek_lparen(const Exp* e)
{
    bool result = false;
    bool stop = false;
    for (int k = e->sp - 1; k >= 0 && !stop; k -= 1)
    {
        const ECtx* x = &e->st[k];
        if (x->i < x->n)
        {
            result = tok_is(&x->t[x->i], '(');
            stop = true;
        }
        else if (x->barrier)
        {
            stop = true;
        }
    }
    return result;
}

static void ex_pop_barrier(Exp* e)
{
    // Contexts above the barrier are exhausted.
    while (e->sp > 0 && !e->st[e->sp - 1].barrier)
    {
        if (e->st[e->sp - 1].name >= 0)
        {
            e->c->names[e->st[e->sp - 1].name].active -= 1;
        }
        e->sp -= 1;
    }
    if (e->sp > 0)
    {
        e->sp -= 1;
    }
}

static Tok tok_number(Ctx* c, uint64_t v, uint8_t flags)
{
    char buf[32];
    const int k = snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v);
    uint8_t* p = ctx_alloc(c, (size_t)k + 1u);
    memcpy(p, buf, (size_t)k + 1u);
    Tok t;
    memset(&t, 0, sizeof(t));
    t.kind = T_NUM;
    t.p = p;
    t.len = (uint32_t)k;
    t.flags = flags;
    return t;
}

static Tok tok_string(Ctx* c, const uint8_t* s, uint32_t n, uint8_t flags)
{
    uint8_t* p = ctx_alloc(c, (size_t)n * 2u + 3u);
    uint32_t k = 0;
    p[k++] = '"';
    for (uint32_t i = 0; i < n; i += 1)
    {
        if (s[i] == '"' || s[i] == '\\')
        {
            p[k++] = '\\';
        }
        p[k++] = s[i];
    }
    p[k++] = '"';
    Tok t;
    memset(&t, 0, sizeof(t));
    t.kind = T_STR;
    t.p = p;
    t.len = k;
    t.flags = flags;
    return t;
}

static Tok stringify(Ctx* c, const Tok* a, uint32_t n, uint8_t flags)
{
    size_t cap = 3;
    for (uint32_t i = 0; i < n; i += 1)
    {
        cap += (size_t)a[i].len * 2u + 1u;
    }
    uint8_t* p = ctx_alloc(c, cap);
    uint32_t k = 0;
    p[k++] = '"';
    for (uint32_t i = 0; i < n; i += 1)
    {
        if (i > 0 && (a[i].flags & F_SPACE))
        {
            p[k++] = ' ';
        }
        const bool lit = a[i].kind == T_STR || a[i].kind == T_CHAR;
        for (uint32_t j = 0; j < a[i].len; j += 1)
        {
            const uint8_t ch = a[i].p[j];
            if (lit && (ch == '"' || ch == '\\'))
            {
                p[k++] = '\\';
            }
            p[k++] = ch;
        }
    }
    p[k++] = '"';
    Tok t;
    memset(&t, 0, sizeof(t));
    t.kind = T_STR;
    t.p = p;
    t.len = k;
    t.flags = flags;
    return t;
}

static bool paste_tokens(Ctx* c, const Tok* l, const Tok* r, Tok* out)
{
    bool ok = true;
    if (l->kind == T_PLACE)
    {
        *out = *r;
        out->flags = l->flags;
    }
    else if (r->kind == T_PLACE)
    {
        *out = *l;
    }
    else
    {
        uint8_t* p = ctx_alloc(c, (size_t)l->len + r->len + 1u);
        memcpy(p, l->p, l->len);
        memcpy(p + l->len, r->p, r->len);
        TokVec v = {0};
        tokenize(c, p, l->len + r->len, &v);
        if (v.n == 1)
        {
            *out = v.v[0];
            out->flags = l->flags & F_SPACE;
        }
        else
        {
            ok = false;
        }
        vec_free(v);
    }
    return ok;
}

static void expand_run(Exp* e, TokVec* out);

typedef struct
{
    Tok* raw;
    uint32_t nraw;
    Tok* exp;
    uint32_t nexp;
    bool expanded;
} Arg;

static void expand_arg(Exp* e, Arg* a)
{
    if (!a->expanded)
    {
        TokVec v = {0};
        ex_push(e, a->raw, a->nraw, -1, true);
        expand_run(e, &v);
        ex_pop_barrier(e);
        a->exp = toks_keep(e->c, v.v, v.n);
        a->nexp = v.n;
        a->expanded = true;
        vec_free(v);
    }
}

// Reads the arguments of m's invocation; the next token is '('.
static bool collect_args(Exp* e, const Macro* m, Arg* args, uint32_t* nargs_out)
{
    Ctx* c = e->c;
    Tok t;
    bool ok = ex_get(e, &t);
    uint32_t nargs = 0;
    TokVec cur = {0};
    uint32_t depth = 1;
    bool any = false;
    while (ok && depth > 0)
    {
        ok = ex_get(e, &t);
        if (ok)
        {
            if (tok_is(&t, '('))
            {
                depth += 1;
            }
            else if (tok_is(&t, ')'))
            {
                depth -= 1;
            }
            if (depth > 0)
            {
                if (depth == 1 && tok_is(&t, ',') && !(m->variadic && nargs + 1u >= m->nparams))
                {
                    if (nargs < 255)
                    {
                        args[nargs].raw = toks_keep(c, cur.v, cur.n);
                        args[nargs].nraw = cur.n;
                        args[nargs].expanded = false;
                        nargs += 1;
                    }
                    cur.n = 0;
                    any = true;
                }
                else
                {
                    vec_push(cur, t);
                    any = true;
                }
            }
        }
    }
    if (ok)
    {
        if (any || m->nparams > 0)
        {
            if (nargs < 255)
            {
                args[nargs].raw = toks_keep(c, cur.v, cur.n);
                args[nargs].nraw = cur.n;
                args[nargs].expanded = false;
                nargs += 1;
            }
        }
        while (nargs < m->nparams && nargs < 255)
        {
            // A missing variadic argument, or too few arguments (reported): empty.
            if (!(m->variadic && nargs + 1u == m->nparams))
            {
                spine_error(c, "too few arguments to a macro");
            }
            args[nargs].raw = toks_keep(c, NULL, 0);
            args[nargs].nraw = 0;
            args[nargs].expanded = false;
            nargs += 1;
        }
        if (nargs > m->nparams && !(m->nparams == 0 && nargs == 1 && args[0].nraw == 0))
        {
            spine_error(c, "too many arguments to a macro");
        }
    }
    else
    {
        spine_error(c, "unterminated macro invocation");
    }
    vec_free(cur);
    *nargs_out = nargs;
    return ok;
}

static void subst(Exp* e, const Macro* m, Arg* args, TokVec* out)
{
    Ctx* c = e->c;
    bool paste = false;
    for (uint32_t i = 0; i < m->nbody; i += 1)
    {
        const Tok* b = &m->body[i];
        if (b->kind == T_HASH && m->funlike && i + 1 < m->nbody && m->body[i + 1].kind == T_PARAM)
        {
            const Arg* a = &args[m->body[i + 1].name];
            Tok s = stringify(c, a->raw, a->nraw, b->flags);
            if (paste && out->n)
            {
                Tok r;
                if (paste_tokens(c, &out->v[out->n - 1], &s, &r))
                {
                    out->v[out->n - 1] = r;
                }
                else
                {
                    vec_push(*out, s);
                }
            }
            else
            {
                vec_push(*out, s);
            }
            paste = false;
            i += 1;
        }
        else if (b->kind == T_PASTE)
        {
            paste = out->n > 0;
        }
        else
        {
            const bool paste_next = i + 1 < m->nbody && m->body[i + 1].kind == T_PASTE;
            const Tok* src = b;
            uint32_t nsrc = 1;
            Tok place;
            bool gnu_comma_keep = false;
            if (b->kind == T_PARAM)
            {
                Arg* a = &args[b->name];
                const bool is_va = m->variadic && b->name + 1u == m->nparams;
                if (paste && is_va && out->n && tok_is(&out->v[out->n - 1], ','))
                {
                    // GNU ", ## __VA_ARGS__": no paste; the comma goes when the argument is empty.
                    if (a->nraw == 0)
                    {
                        out->n -= 1;
                    }
                    gnu_comma_keep = true;
                    paste = false;
                    src = a->raw;
                    nsrc = a->nraw;
                }
                else if (paste || paste_next)
                {
                    src = a->raw;
                    nsrc = a->nraw;
                    if (nsrc == 0)
                    {
                        memset(&place, 0, sizeof(place));
                        place.kind = T_PLACE;
                        place.flags = b->flags;
                        src = &place;
                        nsrc = 1;
                    }
                }
                else
                {
                    expand_arg(e, a);
                    src = a->exp;
                    nsrc = a->nexp;
                }
            }
            (void)gnu_comma_keep;
            for (uint32_t k = 0; k < nsrc; k += 1)
            {
                Tok t = src[k];
                if (k == 0 && b->kind == T_PARAM)
                {
                    t.flags = (uint8_t)((t.flags & ~F_SPACE) | (b->flags & F_SPACE));
                }
                if (k == 0 && paste && out->n)
                {
                    Tok r;
                    if (paste_tokens(c, &out->v[out->n - 1], &t, &r))
                    {
                        out->v[out->n - 1] = r;
                    }
                    else
                    {
                        spine_error(c, "pasting does not give one token");
                        vec_push(*out, t);
                    }
                }
                else
                {
                    vec_push(*out, t);
                }
            }
            paste = false;
        }
    }
    uint32_t w = 0;
    for (uint32_t i = 0; i < out->n; i += 1)
    {
        if (out->v[i].kind != T_PLACE)
        {
            out->v[w++] = out->v[i];
        }
    }
    out->n = w;
}

static VEC(char*) g_has_keys;
static VEC(int) g_has_vals;
static VEC(char*) g_has_unknown;

static int has_lookup(Ctx* c, const char* key)
{
    int v = -1;
    for (uint32_t i = 0; i < g_has_keys.n && v < 0; i += 1)
    {
        if (strcmp(g_has_keys.v[i], key) == 0)
        {
            v = g_has_vals.v[i];
        }
    }
    if (v < 0)
    {
        bool seen = false;
        for (uint32_t i = 0; i < g_has_unknown.n; i += 1)
        {
            seen = seen || strcmp(g_has_unknown.v[i], key) == 0;
        }
        if (!seen)
        {
            vec_push(g_has_unknown, strdup(key));
        }
        c->n_has_unknown += 1;
        v = 0;
    }
    return v;
}

// The spelling of tokens, without spaces: a builtin query's operand.
static char* toks_spell(const Tok* t, uint32_t n)
{
    size_t cap = 1;
    for (uint32_t i = 0; i < n; i += 1)
    {
        cap += t[i].len;
    }
    char* s = xmalloc(cap);
    size_t k = 0;
    for (uint32_t i = 0; i < n; i += 1)
    {
        memcpy(s + k, t[i].p, t[i].len);
        k += t[i].len;
    }
    s[k] = 0;
    return s;
}

static void expand_builtin(Exp* e, const Tok* t, TokVec* out)
{
    Ctx* c = e->c;
    const Name* nm = &c->names[t->name];
    switch (nm->builtin)
    {
        case BI_LINE:
            vec_push(*out, tok_number(c, c->cur_line, t->flags));
            break;
        case BI_INCLUDE_LEVEL:
            vec_push(*out, tok_number(c, c->stack.n >= 2 ? c->stack.n - 2u : 0u, t->flags));
            if (c->census)
            {
                note_read_raw(c, mix64(0x1e7e1u) ^ c->stack.n, 0, 0);
            }
            break;
        case BI_COUNTER:
            vec_push(*out, tok_number(c, c->counter, t->flags));
            if (c->census)
            {
                note_read_raw(c, mix64(0xc0147e4u) ^ c->counter, c->counter_write, 0);
                c->n_counter_if += 1;
            }
            c->counter += 1;
            c->counter_write = c->seq;
            break;
        case BI_FILE:
            vec_push(*out, tok_string(c, (const uint8_t*)e->file->path, (uint32_t)strlen(e->file->path), t->flags));
            break;
        case BI_DATE:
            vec_push(*out, tok_string(c, (const uint8_t*)"Jan  1 2026", 11, t->flags));
            break;
        case BI_TIME:
            vec_push(*out, tok_string(c, (const uint8_t*)"00:00:00", 8, t->flags));
            break;
        case BI_HAS_INCLUDE:
        case BI_HAS_INCLUDE_NEXT:
        case BI_HAS_QUERY:
        {
            // The operand, raw, to the matching ')'.
            TokVec a = {0};
            Tok x;
            bool ok = ex_get(e, &x) && tok_is(&x, '(');
            uint32_t depth = ok ? 1 : 0;
            while (ok && depth > 0)
            {
                ok = ex_get(e, &x);
                if (ok)
                {
                    if (tok_is(&x, '('))
                    {
                        depth += 1;
                    }
                    else if (tok_is(&x, ')'))
                    {
                        depth -= 1;
                    }
                    if (depth > 0)
                    {
                        vec_push(a, x);
                    }
                }
            }
            uint64_t v = 0;
            if (!ok)
            {
                spine_error(c, "bad builtin query");
            }
            else if (nm->builtin == BI_HAS_QUERY)
            {
                char* op = toks_spell(a.v, a.n);
                char key[512];
                snprintf(key, sizeof(key), "%.*s %s", (int)nm->len, (const char*)nm->s, op);
                v = (uint64_t)has_lookup(c, key);
                free(op);
            }
            else
            {
                const uint8_t* s = NULL;
                uint32_t n = 0;
                bool angle = false;
                char* sp = NULL;
                if (a.n == 1 && a.v[0].kind == T_STR && a.v[0].len >= 2)
                {
                    s = a.v[0].p + 1;
                    n = a.v[0].len - 2u;
                }
                else if (a.n >= 2 && tok_is(&a.v[0], '<') && tok_is(&a.v[a.n - 1], '>'))
                {
                    sp = toks_spell(a.v + 1, a.n - 2u);
                    s = (const uint8_t*)sp;
                    n = (uint32_t)strlen(sp);
                    angle = true;
                }
                if (s)
                {
                    v = resolve_include(e->file, s, n, angle, nm->builtin == BI_HAS_INCLUDE_NEXT) ? 1u : 0u;
                }
                else
                {
                    spine_error(c, "__has_include operand");
                }
                free(sp);
            }
            vec_push(*out, tok_number(c, v, t->flags));
            vec_free(a);
            break;
        }
        default:
            vec_push(*out, *t);
            break;
    }
}

static void expand_run(Exp* e, TokVec* out)
{
    Ctx* c = e->c;
    Tok t;
    while (ex_get(e, &t))
    {
        if (t.kind != T_IDENT || (t.flags & F_NOEXP))
        {
            vec_push(*out, t);
        }
        else
        {
            Name* nm = &c->names[t.name];
            if (nm->builtin == BI_DEFINED && e->in_if)
            {
                Tok x;
                bool ok = ex_get(e, &x);
                bool paren = false;
                if (ok && tok_is(&x, '('))
                {
                    paren = true;
                    ok = ex_get(e, &x);
                }
                uint64_t v = 0;
                if (ok && x.kind == T_IDENT)
                {
                    note_read(c, x.name, R_DEFTEST);
                    v = (c->names[x.name].mac >= 0 || (c->names[x.name].builtin && c->names[x.name].builtin != BI_DEFINED && c->names[x.name].builtin != BI_VA_ARGS)) ? 1u : 0u;
                    if (paren)
                    {
                        Tok y;
                        if (!ex_get(e, &y) || !tok_is(&y, ')'))
                        {
                            spine_error(c, "defined without ')'");
                        }
                    }
                }
                else
                {
                    spine_error(c, "defined without a name");
                }
                vec_push(*out, tok_number(c, v, t.flags));
            }
            else if (nm->builtin && nm->builtin != BI_DEFINED && nm->builtin != BI_VA_ARGS)
            {
                expand_builtin(e, &t, out);
            }
            else if (nm->mac < 0)
            {
                note_read(c, t.name, R_NOTMACRO);
                vec_push(*out, t);
            }
            else if (nm->active)
            {
                t.flags |= F_NOEXP;
                vec_push(*out, t);
            }
            else
            {
                macro_ready(c, nm->mac);
                const Macro* m = &c->macros.v[nm->mac];
                note_read(c, t.name, R_VALUE);
                if (!m->funlike)
                {
                    Tok* body = m->body;
                    uint32_t nb = m->nbody;
                    if (nb && (t.flags & F_SPACE) && !(body[0].flags & F_SPACE))
                    {
                        body = toks_keep(c, m->body, nb);
                        body[0].flags |= F_SPACE;
                    }
                    ex_push(e, body, nb, (int32_t)t.name, false);
                }
                else if (ex_peek_lparen(e))
                {
                    Arg args[256];
                    uint32_t nargs = 0;
                    const int32_t mi = nm->mac;
                    if (collect_args(e, m, args, &nargs))
                    {
                        TokVec v = {0};
                        subst(e, &c->macros.v[mi], args, &v);
                        Tok* body = toks_keep(c, v.v, v.n);
                        if (v.n && (t.flags & F_SPACE))
                        {
                            body[0].flags |= F_SPACE;
                        }
                        ex_push(e, body, v.n, (int32_t)t.name, false);
                        vec_free(v);
                    }
                }
                else
                {
                    vec_push(*out, t);
                }
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------------------
// #if expressions
// ---------------------------------------------------------------------------------------------------------

typedef struct
{
    int64_t v;
    bool u;
} Val;

typedef struct
{
    Ctx* c;
    const Tok* t;
    uint32_t n, i;
    bool bad;
} Ev;

static Val ev_cond(Ev* e, bool live);

static Val ev_number(Ev* e, const Tok* t)
{
    Val r = {0, false};
    const uint8_t* p = t->p;
    uint32_t n = t->len;
    uint32_t i = 0;
    uint64_t v = 0;
    uint32_t base = 10;
    if (n >= 2 && p[0] == '0' && (p[1] == 'x' || p[1] == 'X'))
    {
        base = 16;
        i = 2;
    }
    else if (n >= 2 && p[0] == '0' && (p[1] == 'b' || p[1] == 'B'))
    {
        base = 2;
        i = 2;
    }
    else if (n >= 1 && p[0] == '0')
    {
        base = 8;
    }
    bool digits = true;
    while (i < n && digits)
    {
        const uint8_t ch = p[i];
        uint32_t dgt = 99;
        if (ch >= '0' && ch <= '9')
        {
            dgt = ch - '0';
        }
        else if (ch >= 'a' && ch <= 'f')
        {
            dgt = ch - 'a' + 10u;
        }
        else if (ch >= 'A' && ch <= 'F')
        {
            dgt = ch - 'A' + 10u;
        }
        if (dgt < base)
        {
            v = v * base + dgt;
            i += 1;
        }
        else
        {
            digits = false;
        }
    }
    bool u = false;
    while (i < n)
    {
        const uint8_t ch = p[i];
        if (ch == 'u' || ch == 'U')
        {
            u = true;
        }
        else if (ch != 'l' && ch != 'L')
        {
            e->bad = true;
        }
        i += 1;
    }
    if (!u && v > (uint64_t)INT64_MAX)
    {
        u = true;
    }
    r.v = (int64_t)v;
    r.u = u;
    return r;
}

static Val ev_char(Ev* e, const Tok* t)
{
    Val r = {0, false};
    const uint8_t* p = t->p;
    uint32_t n = t->len;
    uint32_t i = 0;
    while (i < n && p[i] != '\'')
    {
        i += 1;
    }
    i += 1;
    int64_t v = 0;
    uint32_t count = 0;
    while (i < n && p[i] != '\'')
    {
        int64_t ch = p[i];
        if (p[i] == '\\' && i + 1 < n)
        {
            i += 1;
            switch (p[i])
            {
                case 'n': ch = '\n'; break;
                case 't': ch = '\t'; break;
                case 'r': ch = '\r'; break;
                case 'a': ch = 7; break;
                case 'b': ch = 8; break;
                case 'f': ch = 12; break;
                case 'v': ch = 11; break;
                case 'e': ch = 27; break;
                case 'x':
                {
                    ch = 0;
                    while (i + 1 < n && ((p[i + 1] >= '0' && p[i + 1] <= '9') || (p[i + 1] >= 'a' && p[i + 1] <= 'f') || (p[i + 1] >= 'A' && p[i + 1] <= 'F')))
                    {
                        i += 1;
                        ch = ch * 16 + (p[i] <= '9' ? p[i] - '0' : (p[i] | 0x20) - 'a' + 10);
                    }
                    break;
                }
                default:
                    if (p[i] >= '0' && p[i] <= '7')
                    {
                        ch = p[i] - '0';
                        uint32_t k = 0;
                        while (k < 2 && i + 1 < n && p[i + 1] >= '0' && p[i + 1] <= '7')
                        {
                            i += 1;
                            ch = ch * 8 + (p[i] - '0');
                            k += 1;
                        }
                    }
                    else
                    {
                        ch = p[i];
                    }
                    break;
            }
        }
        if (count == 0 && p[0] == '\'')
        {
            ch = (int8_t)ch;
        }
        v = count == 0 ? ch : ((v << 8) | (ch & 0xff));
        count += 1;
        i += 1;
    }
    if (count == 0)
    {
        e->bad = true;
    }
    r.v = v;
    return r;
}

static Val ev_unary(Ev* e, bool live)
{
    Val r = {0, false};
    if (e->i >= e->n)
    {
        e->bad = true;
    }
    else
    {
        const Tok* t = &e->t[e->i];
        if (t->kind == T_NUM)
        {
            e->i += 1;
            r = ev_number(e, t);
        }
        else if (t->kind == T_CHAR)
        {
            e->i += 1;
            r = ev_char(e, t);
        }
        else if (t->kind == T_IDENT)
        {
            e->i += 1; // an identifier that is no macro is 0
        }
        else if (tok_is(t, '('))
        {
            e->i += 1;
            r = ev_cond(e, live);
            if (e->i < e->n && tok_is(&e->t[e->i], ')'))
            {
                e->i += 1;
            }
            else
            {
                e->bad = true;
            }
        }
        else if (tok_is(t, '!'))
        {
            e->i += 1;
            const Val a = ev_unary(e, live);
            r.v = a.v == 0;
            r.u = false;
        }
        else if (tok_is(t, '~'))
        {
            e->i += 1;
            const Val a = ev_unary(e, live);
            r.v = ~a.v;
            r.u = a.u;
        }
        else if (tok_is(t, '-'))
        {
            e->i += 1;
            const Val a = ev_unary(e, live);
            r.v = (int64_t)(0u - (uint64_t)a.v);
            r.u = a.u;
        }
        else if (tok_is(t, '+'))
        {
            e->i += 1;
            r = ev_unary(e, live);
        }
        else
        {
            e->bad = true;
            e->i += 1;
        }
    }
    return r;
}

static int ev_prec(const Tok* t)
{
    int p = -1;
    if (t->kind == T_PUNCT)
    {
        switch (t->pk)
        {
            case '*': case '/': case '%': p = 10; break;
            case '+': case '-': p = 9; break;
            case P_SHL: case P_SHR: p = 8; break;
            case '<': case '>': case P_LE: case P_GE: p = 7; break;
            case P_EQ: case P_NE: p = 6; break;
            case '&': p = 5; break;
            case '^': p = 4; break;
            case '|': p = 3; break;
            case P_ANDAND: p = 2; break;
            case P_OROR: p = 1; break;
            default: break;
        }
    }
    return p;
}

static Val ev_binary(Ev* e, int min_prec, bool live)
{
    Val l = ev_unary(e, live);
    bool more = true;
    while (more && e->i < e->n)
    {
        const Tok* t = &e->t[e->i];
        const int p = ev_prec(t);
        if (p < min_prec || p < 0)
        {
            more = false;
        }
        else
        {
            e->i += 1;
            const uint16_t op = t->pk;
            bool rlive = live;
            if (op == P_ANDAND && l.v == 0)
            {
                rlive = false;
            }
            if (op == P_OROR && l.v != 0)
            {
                rlive = false;
            }
            const Val r = ev_binary(e, p + 1, rlive);
            const bool u = l.u || r.u;
            const uint64_t a = (uint64_t)l.v;
            const uint64_t b = (uint64_t)r.v;
            Val o = {0, u};
            switch (op)
            {
                case '*': o.v = (int64_t)(a * b); break;
                case '/':
                case '%':
                    if (b == 0)
                    {
                        if (live)
                        {
                            e->bad = true;
                        }
                    }
                    else if (u)
                    {
                        o.v = (int64_t)(op == '/' ? a / b : a % b);
                    }
                    else if (!(l.v == INT64_MIN && r.v == -1))
                    {
                        o.v = op == '/' ? l.v / r.v : l.v % r.v;
                    }
                    break;
                case '+': o.v = (int64_t)(a + b); break;
                case '-': o.v = (int64_t)(a - b); break;
                case P_SHL: o.v = (int64_t)(b < 64 ? a << b : 0); o.u = l.u; break;
                case P_SHR: o.v = l.u ? (int64_t)(b < 64 ? a >> b : 0) : (b < 64 ? l.v >> b : (l.v < 0 ? -1 : 0)); o.u = l.u; break;
                case '<': o.v = u ? a < b : l.v < r.v; o.u = false; break;
                case '>': o.v = u ? a > b : l.v > r.v; o.u = false; break;
                case P_LE: o.v = u ? a <= b : l.v <= r.v; o.u = false; break;
                case P_GE: o.v = u ? a >= b : l.v >= r.v; o.u = false; break;
                case P_EQ: o.v = a == b; o.u = false; break;
                case P_NE: o.v = a != b; o.u = false; break;
                case '&': o.v = (int64_t)(a & b); break;
                case '^': o.v = (int64_t)(a ^ b); break;
                case '|': o.v = (int64_t)(a | b); break;
                case P_ANDAND: o.v = (a != 0) && (b != 0); o.u = false; break;
                case P_OROR: o.v = (a != 0) || (b != 0); o.u = false; break;
                default: break;
            }
            l = o;
        }
    }
    return l;
}

static Val ev_cond(Ev* e, bool live)
{
    Val c = ev_binary(e, 1, live);
    if (e->i < e->n && tok_is(&e->t[e->i], '?'))
    {
        e->i += 1;
        const Val a = ev_cond(e, live && c.v != 0);
        if (e->i < e->n && tok_is(&e->t[e->i], ':'))
        {
            e->i += 1;
        }
        else
        {
            e->bad = true;
        }
        const Val b = ev_cond(e, live && c.v == 0);
        const bool u = a.u || b.u;
        c = c.v != 0 ? a : b;
        c.u = u;
    }
    return c;
}

static bool eval_if(Ctx* c, const File* f, const Tok* t, uint32_t n)
{
    Exp e;
    e.sp = 0;
    e.c = c;
    e.in_if = true;
    e.file = f;
    TokVec out = {0};
    ex_push(&e, t, n, -1, true);
    expand_run(&e, &out);
    ex_pop_barrier(&e);
    Ev ev;
    ev.c = c;
    ev.t = out.v;
    ev.n = out.n;
    ev.i = 0;
    ev.bad = false;
    const Val v = ev_cond(&ev, true);
    if (ev.bad || ev.i != ev.n || out.n == 0)
    {
        spine_error(c, "bad #if expression");
    }
    vec_free(out);
    return v.v != 0;
}

// ---------------------------------------------------------------------------------------------------------
// Text runs: what the text side asks of the macro store (census only; nothing is expanded)
// ---------------------------------------------------------------------------------------------------------

static int32_t macro_depth(Ctx* c, int32_t mi)
{
    Macro* m = &c->macros.v[mi];
    int32_t result = m->depth;
    if (result == -2)
    {
        result = 0;
    }
    else if (result < 0)
    {
        m->depth = -2;
        int32_t dmax = 0;
        for (uint32_t k = 0; k < c->macros.v[mi].nbody; k += 1)
        {
            const Tok* b = &c->macros.v[mi].body[k];
            if (b->kind == T_IDENT && c->names[b->name].mac >= 0)
            {
                const int32_t dd = 1 + macro_depth(c, c->names[b->name].mac);
                if (dd > dmax)
                {
                    dmax = dd;
                }
            }
        }
        c->macros.v[mi].depth = dmax;
        result = dmax;
    }
    return result;
}

static void closure_build(Ctx* c, int32_t mi)
{
    VEC(uint32_t) stack = {0};
    VEC(uint32_t) list = {0};
    c->visit_gen += 1;
    vec_push(stack, c->macros.v[mi].name);
    while (stack.n)
    {
        const uint32_t x = stack.v[--stack.n];
        if (c->names[x].visit != c->visit_gen)
        {
            c->names[x].visit = c->visit_gen;
            vec_push(list, x);
            if (c->names[x].mac >= 0)
            {
                const Macro* m = &c->macros.v[c->names[x].mac];
                for (uint32_t k = 0; k < m->nbody; k += 1)
                {
                    if (m->body[k].kind == T_IDENT)
                    {
                        vec_push(stack, m->body[k].name);
                    }
                }
            }
        }
    }
    Macro* m = &c->macros.v[mi];
    m->clo_counter = 0;
    m->clo_pragma = 0;
    for (uint32_t k = 0; k < list.n; k += 1)
    {
        const Name* x = &c->names[list.v[k]];
        m->clo_counter |= x->builtin == BI_COUNTER;
        m->clo_pragma |= x->len == 7 && memcmp(x->s, "_Pragma", 7) == 0;
    }
    m->clo = ctx_alloc(c, sizeof(uint32_t) * (list.n + 1u));
    memcpy(m->clo, list.v, sizeof(uint32_t) * list.n);
    m->nclo = list.n;
    m->clo_seq = c->seq;
    vec_free(stack);
    vec_free(list);
}

// One use of a macro at the top level of a text run: could a template flattened at an earlier use serve it?
static void template_use(Ctx* c, int32_t mi)
{
    Macro* m = &c->macros.v[mi];
    if (m->clo_seq == 0)
    {
        closure_build(c, mi);
        c->t_templates += 1;
    }
    else
    {
        uint32_t mx = 0;
        for (uint32_t k = 0; k < m->nclo; k += 1)
        {
            const uint32_t lc = c->names[m->clo[k]].last_change;
            mx = lc > mx ? lc : mx;
        }
        if (mx > m->clo_seq)
        {
            closure_build(c, mi);
            c->t_templates += 1;
            c->t_reval_fail += 1;
        }
    }
    m = &c->macros.v[mi];
    c->t_uses_counter += m->clo_counter;
    c->t_uses_pragma += m->clo_pragma;
    c->t_clo_sum += m->nclo;
    if (m->nclo > c->t_clo_max)
    {
        c->t_clo_max = m->nclo;
    }
    const int32_t dp = macro_depth(c, mi);
    c->t_depth_hist[dp > 15 ? 15 : dp] += 1;
}

// Skips blanks, comments and splices from i; returns the offset of the next token, or b.
static uint32_t text_skip(const uint8_t* d, uint32_t i, uint32_t b)
{
    bool done = false;
    while (i < b && !done)
    {
        if (d[i] <= 0x20)
        {
            i += 1;
        }
        else if (d[i] == '/' && i + 1 < b && d[i + 1] == '*')
        {
            i += 2;
            while (i < b && !(d[i] == '*' && i + 1 < b && d[i + 1] == '/'))
            {
                i += 1;
            }
            i = i < b ? i + 2 : b;
        }
        else if (d[i] == '/' && i + 1 < b && d[i + 1] == '/')
        {
            while (i < b && !(d[i] == '\n' && d[i - 1] != '\\'))
            {
                i += 1;
            }
        }
        else if (d[i] == '\\' && i + 1 < b && d[i + 1] == '\n')
        {
            i += 2;
        }
        else
        {
            done = true;
        }
    }
    return i;
}

static uint32_t text_skip_literal(const uint8_t* d, uint32_t i, uint32_t b)
{
    const uint8_t q = d[i];
    i += 1;
    bool in = true;
    while (i < b && in)
    {
        if (d[i] == '\\' && i + 1 < b)
        {
            i += 2;
        }
        else if (d[i] == q)
        {
            i += 1;
            in = false;
        }
        else if (d[i] == '\n')
        {
            in = false;
        }
        else
        {
            i += 1;
        }
    }
    return i;
}

static void scan_text(Ctx* c, const File* f, uint32_t a, uint32_t b)
{
    const uint8_t* d = f->data;
    uint32_t i = a;
    while (i < b)
    {
        const uint8_t ch = d[i];
        if (ch <= 0x20)
        {
            i += 1;
        }
        else if (ch == '/' && i + 1 < b && (d[i + 1] == '*' || d[i + 1] == '/'))
        {
            i = text_skip(d, i, b);
        }
        else if (ch == '"' || ch == '\'')
        {
            i = text_skip_literal(d, i, b);
        }
        else if ((ch >= '0' && ch <= '9') || (ch == '.' && i + 1 < b && d[i + 1] >= '0' && d[i + 1] <= '9'))
        {
            i += 1;
            while (i < b && (is_ident_cont(d[i]) || d[i] == '.' || ((d[i] == '+' || d[i] == '-') && (d[i - 1] == 'e' || d[i - 1] == 'E' || d[i - 1] == 'p' || d[i - 1] == 'P'))))
            {
                i += 1;
            }
        }
        else if (is_ident_start(ch))
        {
            uint32_t j = i + 1;
            while (j < b && is_ident_cont(d[j]))
            {
                j += 1;
            }
            if (j < b && (d[j] == '"' || d[j] == '\'') && ((j - i == 1 && (ch == 'L' || ch == 'u' || ch == 'U')) || (j - i == 2 && ch == 'u' && d[i + 1] == '8')))
            {
                i = text_skip_literal(d, j, b);
            }
            else
            {
                const uint32_t id = name_intern(c, d + i, j - i);
                Name* nm = &c->names[id];
                c->t_idents += 1;
                i = j;
                if (nm->builtin)
                {
                    if (nm->builtin != BI_DEFINED && nm->builtin != BI_VA_ARGS && nm->builtin != BI_HAS_QUERY && nm->builtin != BI_HAS_INCLUDE && nm->builtin != BI_HAS_INCLUDE_NEXT)
                    {
                        c->t_dyn_uses += 1;
                        if (nm->builtin == BI_COUNTER)
                        {
                            c->n_counter_text += 1;
                        }
                    }
                }
                else if (nm->mac < 0)
                {
                    nm->occ_cur += 1;
                    nm->occ_nonmacro += 1;
                    if (nm->len == 7 && memcmp(nm->s, "_Pragma", 7) == 0)
                    {
                        c->n_pragma_op_text += 1;
                    }
                }
                else
                {
                    const int32_t mi = nm->mac;
                    bool use = true;
                    nm->occ_cur += 1;
                    if (c->macros.v[mi].funlike)
                    {
                        const uint32_t k = text_skip(d, i, b);
                        if (k >= b)
                        {
                            c->t_pending_end += 1;
                            use = false;
                        }
                        else if (d[k] != '(')
                        {
                            c->t_fun_noparen += 1;
                            use = false;
                        }
                        else
                        {
                            uint32_t depth = 0;
                            uint32_t q = k;
                            bool closed = false;
                            while (q < b && !closed)
                            {
                                if (d[q] == '(')
                                {
                                    depth += 1;
                                    q += 1;
                                }
                                else if (d[q] == ')')
                                {
                                    depth -= 1;
                                    q += 1;
                                    closed = depth == 0;
                                }
                                else if (d[q] == '"' || d[q] == '\'')
                                {
                                    q = text_skip_literal(d, q, b);
                                }
                                else if (d[q] == '/' && q + 1 < b && (d[q + 1] == '*' || d[q + 1] == '/'))
                                {
                                    q = text_skip(d, q, b);
                                }
                                else
                                {
                                    q += 1;
                                }
                            }
                            if (!closed)
                            {
                                c->t_span_calls += 1;
                            }
                            c->t_fun_uses += 1;
                        }
                    }
                    else
                    {
                        c->t_obj_uses += 1;
                    }
                    if (use)
                    {
                        c->t_macro_uses += 1;
                        nm->occ_macro += 1;
                        nm->used_text = 1;
                        c->macros.v[mi].text_uses += 1;
                        template_use(c, mi);
                    }
                }
            }
        }
        else
        {
            i += 1;
        }
    }
}

// ---------------------------------------------------------------------------------------------------------
// Layer 1: the spine
// ---------------------------------------------------------------------------------------------------------

typedef struct
{
    uint64_t* v;
    uint32_t n, cap;
} KeySet;
static KeySet g_memo_batch;

static bool keyset_add(KeySet* s, uint64_t key)
{
    key |= 1u;
    if ((s->n + 1u) * 2u > s->cap)
    {
        const uint32_t ncap = s->cap ? s->cap * 2u : 1024u;
        uint64_t* nv = calloc(ncap, 8);
        for (uint32_t i = 0; i < s->cap; i += 1)
        {
            if (s->v[i])
            {
                uint32_t sl = (uint32_t)(s->v[i] >> 8) & (ncap - 1u);
                while (nv[sl])
                {
                    sl = (sl + 1u) & (ncap - 1u);
                }
                nv[sl] = s->v[i];
            }
        }
        free(s->v);
        s->v = nv;
        s->cap = ncap;
    }
    uint32_t sl = (uint32_t)(key >> 8) & (s->cap - 1u);
    bool found = false;
    while (s->v[sl] && !found)
    {
        if (s->v[sl] == key)
        {
            found = true;
        }
        else
        {
            sl = (sl + 1u) & (s->cap - 1u);
        }
    }
    if (!found)
    {
        s->v[sl] = key;
        s->n += 1;
    }
    return found;
}

static int cmp_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return x < y ? -1 : (x > y ? 1 : 0);
}

static void note_run(Ctx* c, File* f, uint32_t run, uint32_t a, uint32_t b)
{
    if (a < b)
    {
        c->runs_active += 1;
        c->bytes_active_text += b - a;
        if (c->census)
        {
            f->run_active[run >> 6] |= UINT64_C(1) << (run & 63u);
            scan_text(c, f, a, b);
        }
    }
}

static void run_file(Ctx* c, File* f, KeySet* memo_tu);

static void do_include(Ctx* c, File* f, const Dir* d, bool next, bool import, KeySet* memo_tu)
{
    const uint8_t* p = f->data;
    uint32_t i = d->arg;
    while (i < d->end && p[i] <= 0x20 && p[i] != '\n')
    {
        i += 1;
    }
    const uint8_t* name = NULL;
    uint32_t len = 0;
    bool angle = false;
    char* owned = NULL;
    if (i < d->end && (p[i] == '"' || p[i] == '<'))
    {
        const uint8_t q = p[i] == '"' ? '"' : '>';
        uint32_t j = i + 1;
        while (j < d->end && p[j] != q && p[j] != '\n')
        {
            j += 1;
        }
        if (j < d->end && p[j] == q)
        {
            name = p + i + 1;
            len = j - i - 1;
            angle = q == '>';
        }
    }
    else
    {
        c->n_include_macro += 1;
        TokVec t = {0};
        dir_tokens(c, f, d, &t);
        Exp e;
        e.sp = 0;
        e.c = c;
        e.in_if = false;
        e.file = f;
        TokVec out = {0};
        ex_push(&e, toks_keep(c, t.v, t.n), t.n, -1, true);
        expand_run(&e, &out);
        ex_pop_barrier(&e);
        if (out.n == 1 && out.v[0].kind == T_STR && out.v[0].len >= 2)
        {
            name = out.v[0].p + 1;
            len = out.v[0].len - 2u;
        }
        else if (out.n >= 2 && tok_is(&out.v[0], '<') && tok_is(&out.v[out.n - 1], '>'))
        {
            owned = toks_spell(out.v + 1, out.n - 2u);
            name = (const uint8_t*)owned;
            len = (uint32_t)strlen(owned);
            angle = true;
        }
        vec_free(t);
        vec_free(out);
    }
    if (!name)
    {
        spine_error(c, "bad #include");
    }
    else
    {
        File* inc = resolve_include(f, name, len, angle, next);
        if (!inc)
        {
            spine_error(c, "include not found: %.*s", (int)len, (const char*)name);
        }
        else
        {
            if (inc->id >= c->once_cap)
            {
                const uint32_t ncap = (inc->id + 1u) * 2u;
                c->once_seq = xrealloc(c->once_seq, sizeof(uint32_t) * ncap);
                memset(c->once_seq + c->once_cap, 0, sizeof(uint32_t) * (ncap - c->once_cap));
                c->once_cap = ncap;
            }
            const uint32_t once = c->once_seq[inc->id];
            if (c->census)
            {
                Read r;
                r.seq = c->seq;
                r.name = inc->id;
                r.w = once;
                r.kind = R_ONCE;
                r.fact = once ? 1u : 0u;
                vec_push(c->reads, r);
                note_read_raw(c, mix64(0x0ce0ce0ceu + inc->id) ^ r.fact, once, 0);
            }
            if (once)
            {
                c->n_once_skip += 1;
            }
            else
            {
                if (import)
                {
                    c->once_seq[inc->id] = c->seq;
                }
                run_file(c, inc, memo_tu);
            }
        }
    }
    free(owned);
}

static void do_pragma(Ctx* c, File* f, const Dir* d)
{
    TokVec t = {0};
    dir_tokens(c, f, d, &t);
    if (t.n >= 1 && t.v[0].kind == T_IDENT)
    {
        const Name* nm = &c->names[t.v[0].name];
        if (nm->len == 4 && memcmp(nm->s, "once", 4) == 0)
        {
            if (f->id >= c->once_cap)
            {
                const uint32_t ncap = (f->id + 1u) * 2u;
                c->once_seq = xrealloc(c->once_seq, sizeof(uint32_t) * ncap);
                memset(c->once_seq + c->once_cap, 0, sizeof(uint32_t) * (ncap - c->once_cap));
                c->once_cap = ncap;
            }
            if (!c->once_seq[f->id])
            {
                c->once_seq[f->id] = c->seq;
            }
        }
        else if ((nm->len == 10 && memcmp(nm->s, "push_macro", 10) == 0) || (nm->len == 9 && memcmp(nm->s, "pop_macro", 9) == 0))
        {
            const bool push = nm->len == 10;
            c->n_push_pop += 1;
            if (t.n >= 4 && tok_is(&t.v[1], '(') && t.v[2].kind == T_STR && t.v[2].len >= 2)
            {
                const uint32_t id = name_intern(c, t.v[2].p + 1, t.v[2].len - 2u);
                if (push)
                {
                    Push pu;
                    pu.name = id;
                    pu.mac = c->names[id].mac;
                    pu.prev = c->names[id].push_head;
                    vec_push(c->pushes, pu);
                    c->names[id].push_head = c->pushes.n;
                }
                else if (c->names[id].push_head)
                {
                    const Push pu = c->pushes.v[c->names[id].push_head - 1u];
                    c->names[id].push_head = pu.prev;
                    note_write(c, id, pu.mac, pu.mac != c->names[id].mac);
                }
            }
        }
    }
    vec_free(t);
}

// The name operand of #ifdef, #ifndef, #undef, read in place when the line is simple.
static uint32_t dir_name(Ctx* c, File* f, const Dir* d)
{
    uint32_t id = dir_name_fast(c, d);
    if (!id)
    {
        TokVec t = {0};
        dir_tokens(c, f, d, &t);
        if (t.n >= 1 && t.v[0].kind == T_IDENT)
        {
            id = t.v[0].name;
        }
        vec_free(t);
    }
    return id;
}

static bool name_defined(const Ctx* c, uint32_t id)
{
    const Name* nm = &c->names[id];
    return nm->mac >= 0 || (nm->builtin && nm->builtin != BI_DEFINED && nm->builtin != BI_VA_ARGS);
}

static bool do_cond(Ctx* c, File* f, const Dir* d)
{
    bool taken = false;
    c->n_cond_eval += 1;
    if (d->kind == D_IFDEF || d->kind == D_IFNDEF || d->kind == D_ELIFDEF || d->kind == D_ELIFNDEF)
    {
        const uint32_t id = dir_name(c, f, d);
        c->n_cond_simple += 1;
        if (!id)
        {
            spine_error(c, "#ifdef without a name");
        }
        else
        {
            note_read(c, id, R_DEFTEST);
            taken = name_defined(c, id) == (d->kind == D_IFDEF || d->kind == D_ELIFDEF);
        }
    }
    else
    {
        TokVec t = {0};
        dir_tokens(c, f, d, &t);
        // defined(X), !defined(X), a name or a number alone: no expression machinery needed.
        uint32_t k = 0;
        if (k < t.n && tok_is(&t.v[k], '!'))
        {
            k += 1;
        }
        if (k < t.n && t.v[k].kind == T_IDENT && c->names[t.v[k].name].builtin == BI_DEFINED)
        {
            if (k + 2 == t.n || (k + 4 == t.n && tok_is(&t.v[k + 1], '(')))
            {
                c->n_cond_simple += 1;
            }
        }
        else if (k + 1 == t.n && (t.v[k].kind == T_NUM || t.v[k].kind == T_IDENT))
        {
            c->n_cond_simple += 1;
        }
        taken = eval_if(c, f, toks_keep(c, t.v, t.n), t.n);
        vec_free(t);
    }
    if (taken)
    {
        c->n_cond_true += 1;
    }
    return taken;
}

static void run_file(Ctx* c, File* f, KeySet* memo_tu)
{
    file_digest(f);
    if (c->stack.n > 200)
    {
        spine_error(c, "#include nested too deeply");
    }
    else
    {
        c->seq += 1;
        f->instances += 1;
        c->bytes_entered += f->size;
        const uint32_t self = c->insts.n;
        {
            Inst in;
            memset(&in, 0, sizeof(in));
            in.f = f;
            in.enter_seq = c->seq;
            in.parent = c->stack.n ? c->stack.v[c->stack.n - 1u] : UINT32_MAX;
            in.e_hash = mix64(f->id + 0x1234u);
            in.events_incl = c->n_events;
            in.writes_incl = c->n_writes;
            in.runs_incl = (uint32_t)c->runs_active;
            in.insts_incl = self;
            vec_push(c->insts, in);
        }
        vec_push(c->stack, self);
        File* const saved_file = c->cur_file;
        const uint32_t saved_level = c->cur_level;
        c->cur_file = f;
        const Dir* dirs = f->dirs.v;
        const uint32_t n = f->dirs.n;
        const uint32_t maxd = f->maxdepth;
        uint32_t* const chain = xmalloc(sizeof(uint32_t) * (maxd + 2u) * 3u);
        uint32_t* const saved = chain + maxd + 2u;
        uint32_t* const pushed = saved + maxd + 2u;
        memset(pushed, 0, sizeof(uint32_t) * (maxd + 2u));
        const bool is_main = f == c->main_file;
        int32_t line_delta = 0;
        note_run(c, f, 0, 0, n ? dirs[0].off : f->size);
        uint32_t i = 0;
        bool jumped = false;
        while (i < n && !c->failed)
        {
            const Dir* d = &dirs[i];
            uint32_t next = i + 1;
            bool run_after = true;
            c->cur_line = (uint32_t)((int32_t)d->line + line_delta);
            const bool is_if = d->kind == D_IF || d->kind == D_IFDEF || d->kind == D_IFNDEF;
            const bool is_elif = d->kind == D_ELIF || d->kind == D_ELIFDEF || d->kind == D_ELIFNDEF;
            if ((is_elif || d->kind == D_ELSE) && !jumped)
            {
                // The group's taken branch ends here: go to its #endif.
                uint32_t j = i;
                while (j != UINT32_MAX && dirs[j].kind != D_ENDIF)
                {
                    j = dirs[j].link;
                }
                next = j == UINT32_MAX ? n : j;
                run_after = false;
                if (j == UINT32_MAX)
                {
                    spine_error(c, "unterminated conditional");
                }
            }
            else
            {
                c->seq += 1;
                c->n_events += 1;
                c->n_dir[d->kind] += 1;
                c->bytes_active_dir += d->end - d->off;
                c->read_level = 0;
                if (is_main)
                {
                    c->main_off = d->off;
                    if (c->census)
                    {
                        vec_push(c->bound_off, d->off);
                        vec_push(c->bound_seq, c->seq);
                    }
                }
                if (c->census)
                {
                    Event ev;
                    ev.seq = c->seq;
                    ev.kind = d->kind;
                    ev.is_cond = (is_if || is_elif) ? 1 : 0;
                    ev.depth = (uint8_t)(c->stack.n > 255 ? 255 : c->stack.n);
                    vec_push(c->events, ev);
                }
                if (is_if || is_elif)
                {
                    const bool taken = do_cond(c, f, d);
                    uint32_t lvl = 1u + (c->cur_level > c->read_level ? c->cur_level : c->read_level);
                    if (is_elif && chain[d->depth] > lvl)
                    {
                        lvl = chain[d->depth];
                    }
                    chain[d->depth] = lvl;
                    c->level_hist[lvl > 63 ? 63 : lvl] += 1;
                    if (lvl > c->level_max)
                    {
                        c->level_max = lvl;
                    }
                    jumped = false;
                    if (taken)
                    {
                        saved[d->depth] = c->cur_level;
                        pushed[d->depth] = 1;
                        c->cur_level = lvl;
                    }
                    else
                    {
                        next = d->link == UINT32_MAX ? n : d->link;
                        run_after = false;
                        jumped = true;
                        if (d->link == UINT32_MAX)
                        {
                            spine_error(c, "unterminated conditional");
                        }
                    }
                }
                else if (d->kind == D_ELSE)
                {
                    jumped = false;
                    saved[d->depth] = c->cur_level;
                    pushed[d->depth] = 1;
                    c->cur_level = chain[d->depth];
                }
                else if (d->kind == D_ENDIF)
                {
                    jumped = false;
                    if (pushed[d->depth])
                    {
                        c->cur_level = saved[d->depth];
                        pushed[d->depth] = 0;
                    }
                }
                else
                {
                    switch (d->kind)
                    {
                        case D_DEFINE:
                            if (c->census || !do_define_lazy(c, f, d))
                            {
                                TokVec t = {0};
                                dir_tokens(c, f, d, &t);
                                do_define(c, t.v, t.n);
                                vec_free(t);
                            }
                            break;
                        case D_UNDEF:
                        {
                            const uint32_t id = dir_name(c, f, d);
                            if (!id)
                            {
                                spine_error(c, "#undef without a name");
                            }
                            else if (c->names[id].mac >= 0)
                            {
                                note_write(c, id, -1, true);
                            }
                            else
                            {
                                c->n_undef_noop += 1;
                                note_write(c, id, -1, false);
                            }
                            break;
                        }
                        case D_INCLUDE:
                            do_include(c, f, d, false, false, memo_tu);
                            dirs = f->dirs.v;
                            break;
                        case D_INCLUDE_NEXT:
                            do_include(c, f, d, true, false, memo_tu);
                            break;
                        case D_IMPORT:
                            do_include(c, f, d, false, true, memo_tu);
                            break;
                        case D_PRAGMA:
                            do_pragma(c, f, d);
                            break;
                        case D_LINE:
                        {
                            TokVec t = {0};
                            dir_tokens(c, f, d, &t);
                            if (t.n >= 1 && t.v[0].kind == T_NUM)
                            {
                                line_delta = (int32_t)strtoul((const char*)t.v[0].p, NULL, 10) - (int32_t)(d->line + 1u);
                            }
                            vec_free(t);
                            break;
                        }
                        case D_ERROR:
                            spine_error(c, "#error reached");
                            break;
                        case D_OTHER:
                            c->n_unsupported += 1;
                            break;
                        default:
                            break;
                    }
                    c->cur_file = f;
                }
            }
            if (run_after)
            {
                const uint32_t a = d->end;
                const uint32_t b = i + 1 < n ? dirs[i + 1].off : f->size;
                note_run(c, f, i + 1, a, b);
            }
            i = next;
        }
        free(chain);
        c->cur_file = saved_file;
        c->cur_level = saved_level;
        c->stack.n -= 1;
        Inst* in = &c->insts.v[self];
        in->events_incl = c->n_events - in->events_incl;
        in->writes_incl = c->n_writes - in->writes_incl;
        in->runs_incl = (uint32_t)c->runs_active - in->runs_incl;
        in->insts_incl = c->insts.n - in->insts_incl;
        if (c->census)
        {
            qsort(in->e_set.v, in->e_set.n, 8, cmp_u64);
            uint32_t dn = 0;
            for (uint32_t k = 0; k < in->e_set.n; k += 1)
            {
                if (k == 0 || in->e_set.v[k] != in->e_set.v[k - 1])
                {
                    dn += 1;
                }
            }
            in->e_distinct = dn;
            vec_free(in->e_set);
            const uint64_t key = mix64(in->e_hash ^ ((uint64_t)f->id << 40));
            in->hit_tu = keyset_add(memo_tu, key);
            in->hit_batch = keyset_add(&g_memo_batch, key);
        }
    }
}

// ---------------------------------------------------------------------------------------------------------
// A translation unit
// ---------------------------------------------------------------------------------------------------------

static File* g_preamble;
static const char* const g_has_names[] = {"__has_attribute", "__has_builtin", "__has_feature", "__has_extension", "__has_c_attribute", "__has_cpp_attribute",
                                          "__has_declspec_attribute", "__has_warning", "__is_identifier", "__has_constexpr_builtin", "__is_target_arch",
                                          "__is_target_vendor", "__is_target_os", "__is_target_environment", "__has_embed", "__building_module"};

static void ctx_init(Ctx* c, bool census)
{
    memset(c, 0, sizeof(*c));
    c->census = census;
    c->gen = ++g_tu_gen;
    c->n_defined = name_cstr(c, "defined");
    c->names[c->n_defined].builtin = BI_DEFINED;
    c->n_va_args = name_cstr(c, "__VA_ARGS__");
    c->names[c->n_va_args].builtin = BI_VA_ARGS;
    c->names[name_cstr(c, "__LINE__")].builtin = BI_LINE;
    c->names[name_cstr(c, "__FILE__")].builtin = BI_FILE;
    c->names[name_cstr(c, "__BASE_FILE__")].builtin = BI_FILE;
    c->names[name_cstr(c, "__FILE_NAME__")].builtin = BI_FILE;
    c->names[name_cstr(c, "__COUNTER__")].builtin = BI_COUNTER;
    c->names[name_cstr(c, "__INCLUDE_LEVEL__")].builtin = BI_INCLUDE_LEVEL;
    c->names[name_cstr(c, "__DATE__")].builtin = BI_DATE;
    c->names[name_cstr(c, "__TIME__")].builtin = BI_TIME;
    c->names[name_cstr(c, "__TIMESTAMP__")].builtin = BI_DATE;
    c->names[name_cstr(c, "__has_include")].builtin = BI_HAS_INCLUDE;
    c->names[name_cstr(c, "__has_include_next")].builtin = BI_HAS_INCLUDE_NEXT;
    for (size_t i = 0; i < sizeof(g_has_names) / sizeof(g_has_names[0]); i += 1)
    {
        c->names[name_cstr(c, g_has_names[i])].builtin = BI_HAS_QUERY;
    }
}

static void ctx_free(Ctx* c)
{
    arena_reset(&c->arena);
    free(c->names);
    free(c->name_ht);
    free(c->once_seq);
    vec_free(c->macros);
    vec_free(c->writes);
    vec_free(c->reads);
    vec_free(c->events);
    for (uint32_t i = 0; i < c->insts.n; i += 1)
    {
        vec_free(c->insts.v[i].e_set);
    }
    vec_free(c->insts);
    vec_free(c->stack);
    vec_free(c->pushes);
    vec_free(c->bound_off);
    vec_free(c->bound_seq);
}

static uint32_t g_main_enter_seq;

static bool run_tu(Ctx* c, const char* path, KeySet* memo_tu)
{
    bool ok = true;
    File* main_file = file_open(path, -1);
    if (!main_file)
    {
        fprintf(stderr, "ppspine: cannot open %s\n", path);
        ok = false;
    }
    else
    {
        run_file(c, g_preamble, memo_tu);
        c->main_file = main_file;
        g_main_enter_seq = c->seq + 1u;
        run_file(c, main_file, memo_tu);
    }
    return ok;
}

// ---------------------------------------------------------------------------------------------------------
// Census
// ---------------------------------------------------------------------------------------------------------

#define NK 3
#define ND 5
static const uint32_t g_chunk_k[NK] = {8, 64, 512};
static const uint32_t g_chunk_d[ND] = {1, 2, 4, 8, UINT32_MAX};

typedef struct
{
    uint64_t tus;
    uint64_t events, n_dir[D_KINDS];
    uint64_t cond_eval, cond_simple, cond_true;
    uint64_t define_benign, undef_noop, errors, unsupported, has_unknown, include_macro, once_skip, push_pop, counter_if, counter_text, pragma_op_text;
    uint64_t bytes_entered, bytes_text, bytes_dir, runs;
    uint64_t insts, inst_hit_tu, inst_hit_batch, ev_replay_tu, ev_replay_batch, facts_tu, facts_batch, writes_replay_tu, writes_replay_batch;
    uint64_t facts_max_batch;
    uint64_t reads, reads_deftest, reads_value, reads_notmacro, reads_once;
    uint64_t reads_never_written, reads_preamble, reads_same_file_inst, reads_other;
    uint64_t level_hist[64];
    uint32_t level_max;
    uint64_t chunks[NK], chunk_conf[NK][ND], chunk_ev[NK], chunk_ev_conf[NK][ND], chunk_ev_tail[NK][ND], reads_conf[NK][ND];
    uint64_t names_macro, names_v1, names_v2, names_v3p, versions;
    uint64_t names_used_text, names_used_cond, macros_reach;
    uint64_t t_idents, t_macro_uses, t_obj_uses, t_fun_uses, t_fun_noparen, t_span_calls, t_pending_end, t_dyn_uses;
    uint64_t t_templates, t_reval_fail, t_clo_sum, t_clo_max, t_depth_hist[16], t_uses_counter, t_uses_pragma;
    uint64_t occ_macro_names, occ_final_ok, occ_single_write, occ_multi_write, occ_before_def, names_before_def;
    uint64_t occ_never;
} Census;

static Census G;

static void census_tu(Ctx* c)
{
    G.tus += 1;
    G.events += c->n_events;
    for (uint32_t k = 0; k < D_KINDS; k += 1)
    {
        G.n_dir[k] += c->n_dir[k];
    }
    G.cond_eval += c->n_cond_eval;
    G.cond_simple += c->n_cond_simple;
    G.cond_true += c->n_cond_true;
    G.define_benign += c->n_define_benign;
    G.undef_noop += c->n_undef_noop;
    G.errors += c->n_errors;
    G.unsupported += c->n_unsupported;
    G.has_unknown += c->n_has_unknown;
    G.include_macro += c->n_include_macro;
    G.once_skip += c->n_once_skip;
    G.push_pop += c->n_push_pop;
    G.counter_if += c->n_counter_if;
    G.counter_text += c->n_counter_text;
    G.pragma_op_text += c->n_pragma_op_text;
    G.bytes_entered += c->bytes_entered;
    G.bytes_text += c->bytes_active_text;
    G.bytes_dir += c->bytes_active_dir;
    G.runs += c->runs_active;
    // File transformers: an instance replays when an earlier instance of its file read the same facts and no
    // enclosing instance already replays.
    {
        bool* cov_tu = calloc(c->insts.n + 1u, 1);
        bool* cov_b = calloc(c->insts.n + 1u, 1);
        for (uint32_t i = 0; i < c->insts.n; i += 1)
        {
            const Inst* in = &c->insts.v[i];
            const bool ptu = in->parent != UINT32_MAX && (cov_tu[in->parent] || c->insts.v[in->parent].hit_tu);
            const bool pb = in->parent != UINT32_MAX && (cov_b[in->parent] || c->insts.v[in->parent].hit_batch);
            cov_tu[i] = ptu;
            cov_b[i] = pb;
            if (in->f != g_preamble && in->f != c->main_file)
            {
                G.insts += 1;
                if (in->hit_tu && !ptu)
                {
                    G.inst_hit_tu += 1;
                    G.ev_replay_tu += in->events_incl;
                    G.facts_tu += in->e_distinct;
                    G.writes_replay_tu += in->writes_incl;
                }
                if (in->hit_batch && !pb)
                {
                    G.inst_hit_batch += 1;
                    G.ev_replay_batch += in->events_incl;
                    G.facts_batch += in->e_distinct;
                    G.writes_replay_batch += in->writes_incl;
                    if (in->e_distinct > G.facts_max_batch)
                    {
                        G.facts_max_batch = in->e_distinct;
                    }
                }
            }
        }
        free(cov_tu);
        free(cov_b);
    }
    // Reads: what wrote the fact they consulted.
    for (uint32_t i = 0; i < c->reads.n; i += 1)
    {
        const Read* r = &c->reads.v[i];
        if (r->seq >= g_main_enter_seq)
        {
            G.reads += 1;
            switch (r->kind)
            {
                case R_DEFTEST: G.reads_deftest += 1; break;
                case R_VALUE: G.reads_value += 1; break;
                case R_NOTMACRO: G.reads_notmacro += 1; break;
                default: G.reads_once += 1; break;
            }
            if (r->w == 0)
            {
                G.reads_never_written += 1;
            }
            else if (r->w < g_main_enter_seq)
            {
                G.reads_preamble += 1;
            }
            else
            {
                G.reads_other += 1;
            }
        }
    }
    for (uint32_t k = 0; k < 64; k += 1)
    {
        G.level_hist[k] += c->level_hist[k];
    }
    if (c->level_max > G.level_max)
    {
        G.level_max = c->level_max;
    }
    // Chunks of the main file, cut at its interpreted directives.
    const uint32_t msize = c->main_file->size;
    for (uint32_t ki = 0; ki < NK; ki += 1)
    {
        const uint32_t K = g_chunk_k[ki];
        VEC(uint32_t) bseq = {0};
        vec_push(bseq, g_main_enter_seq);
        uint32_t bi = 0;
        for (uint32_t k = 1; k < K; k += 1)
        {
            const uint32_t target = (uint32_t)((uint64_t)msize * k / K);
            while (bi < c->bound_off.n && c->bound_off.v[bi] < target)
            {
                bi += 1;
            }
            if (bi < c->bound_off.n && c->bound_seq.v[bi] > bseq.v[bseq.n - 1])
            {
                vec_push(bseq, c->bound_seq.v[bi]);
            }
        }
        const uint32_t nc = bseq.n;
        vec_push(bseq, c->seq + 1u);
        uint32_t* cev = calloc(nc, sizeof(uint32_t));
        uint32_t* first = xmalloc(sizeof(uint32_t) * nc * ND);
        memset(first, 0xff, sizeof(uint32_t) * nc * ND);
        uint32_t ci = 0;
        for (uint32_t i = 0; i < c->events.n; i += 1)
        {
            const uint32_t s = c->events.v[i].seq;
            if (s >= g_main_enter_seq)
            {
                while (ci + 1 < nc && s >= bseq.v[ci + 1])
                {
                    ci += 1;
                }
                cev[ci] += 1;
            }
        }
        ci = 0;
        for (uint32_t i = 0; i < c->reads.n; i += 1)
        {
            const Read* r = &c->reads.v[i];
            if (r->seq >= g_main_enter_seq)
            {
                while (ci + 1 < nc && r->seq >= bseq.v[ci + 1])
                {
                    ci += 1;
                }
                if (ci > 0 && r->w < bseq.v[ci])
                {
                    for (uint32_t di = 0; di < ND; di += 1)
                    {
                        const uint32_t dd = g_chunk_d[di];
                        const uint32_t snap = bseq.v[dd >= ci ? 0 : ci - dd];
                        if (r->w >= snap)
                        {
                            bool differs;
                            if (r->kind == R_ONCE)
                            {
                                differs = r->fact != 0; // marked once after the snapshot
                            }
                            else if (c->names[r->name].builtin)
                            {
                                differs = false;
                            }
                            else
                            {
                                const uint64_t fb = fact_before(c, r->name, snap);
                                differs = r->kind == R_DEFTEST ? ((fb != 0) != (r->fact != 0)) : fb != r->fact;
                            }
                            if (differs)
                            {
                                G.reads_conf[ki][di] += 1;
                                if (first[ci * ND + di] == UINT32_MAX)
                                {
                                    // Events of the chunk before this read.
                                    uint32_t before = 0;
                                    for (uint32_t q = 0; q < c->events.n; q += 1)
                                    {
                                        const uint32_t s = c->events.v[q].seq;
                                        if (s >= bseq.v[ci] && s < r->seq)
                                        {
                                            before += 1;
                                        }
                                    }
                                    first[ci * ND + di] = before;
                                }
                            }
                        }
                    }
                }
            }
        }
        G.chunks[ki] += nc;
        for (uint32_t q = 0; q < nc; q += 1)
        {
            G.chunk_ev[ki] += cev[q];
            for (uint32_t di = 0; di < ND; di += 1)
            {
                if (first[q * ND + di] != UINT32_MAX)
                {
                    G.chunk_conf[ki][di] += 1;
                    G.chunk_ev_conf[ki][di] += cev[q];
                    G.chunk_ev_tail[ki][di] += cev[q] - first[q * ND + di];
                }
            }
        }
        free(cev);
        free(first);
        vec_free(bseq);
    }
    // Names and versions.
    for (uint32_t i = 1; i < c->nnames; i += 1)
    {
        const Name* nm = &c->names[i];
        const uint64_t occ = (uint64_t)nm->occ_cur + nm->occ_nonfinal;
        if (nm->ever_macro)
        {
            G.names_macro += 1;
            G.versions += nm->nver;
            if (nm->nver == 1)
            {
                G.names_v1 += 1;
            }
            else if (nm->nver == 2)
            {
                G.names_v2 += 1;
            }
            else
            {
                G.names_v3p += 1;
            }
            G.names_used_text += nm->used_text;
            G.names_used_cond += nm->used_cond;
            G.occ_macro_names += occ;
            G.occ_final_ok += nm->occ_cur;
            if (nm->nver == 1)
            {
                G.occ_single_write += occ;
            }
            else
            {
                G.occ_multi_write += occ;
            }
            if (nm->occ_nonmacro && nm->nver >= 1)
            {
                G.occ_before_def += nm->occ_nonmacro;
                G.names_before_def += 1;
            }
        }
        else
        {
            G.occ_never += occ;
        }
    }
    G.t_idents += c->t_idents;
    G.t_macro_uses += c->t_macro_uses;
    G.t_obj_uses += c->t_obj_uses;
    G.t_fun_uses += c->t_fun_uses;
    G.t_fun_noparen += c->t_fun_noparen;
    G.t_span_calls += c->t_span_calls;
    G.t_pending_end += c->t_pending_end;
    G.t_dyn_uses += c->t_dyn_uses;
    G.t_templates += c->t_templates;
    G.t_reval_fail += c->t_reval_fail;
    G.t_clo_sum += c->t_clo_sum;
    G.t_uses_counter += c->t_uses_counter;
    G.t_uses_pragma += c->t_uses_pragma;
    if (c->t_clo_max > G.t_clo_max)
    {
        G.t_clo_max = c->t_clo_max;
    }
    for (uint32_t k = 0; k < 16; k += 1)
    {
        G.t_depth_hist[k] += c->t_depth_hist[k];
    }
}

static double pct(uint64_t a, uint64_t b)
{
    return b ? 100.0 * (double)a / (double)b : 0.0;
}

static void census_print(void)
{
    printf("== spine\n");
    printf("tus %llu  files %u  file_bytes_distinct %llu\n", (unsigned long long)G.tus, g_files.n, (unsigned long long)g_digest_bytes);
    printf("events %llu  (directives interpreted; skipped groups cost one jump)\n", (unsigned long long)G.events);
    printf("by_kind");
    for (uint32_t k = 0; k < D_KINDS; k += 1)
    {
        if (G.n_dir[k])
        {
            printf(" %s=%llu", g_dir_names[k], (unsigned long long)G.n_dir[k]);
        }
    }
    printf("\n");
    printf("cond_eval %llu  simple %llu (%.1f%%)  true %llu\n", (unsigned long long)G.cond_eval, (unsigned long long)G.cond_simple, pct(G.cond_simple, G.cond_eval),
           (unsigned long long)G.cond_true);
    printf("define_benign %llu  undef_noop %llu  include_macro_operand %llu  once_skip %llu  push_pop_macro %llu\n", (unsigned long long)G.define_benign,
           (unsigned long long)G.undef_noop, (unsigned long long)G.include_macro, (unsigned long long)G.once_skip, (unsigned long long)G.push_pop);
    printf("barriers: counter_in_if %llu  counter_in_text %llu  _Pragma_in_text %llu\n", (unsigned long long)G.counter_if, (unsigned long long)G.counter_text,
           (unsigned long long)G.pragma_op_text);
    printf("errors %llu  unsupported_directives %llu  unknown_has_queries %llu\n", (unsigned long long)G.errors, (unsigned long long)G.unsupported,
           (unsigned long long)G.has_unknown);
    printf("bytes_entered %llu  active_text %llu (%.1f%%)  active_directive %llu (%.1f%%)  skipped %.1f%%  text_runs %llu\n", (unsigned long long)G.bytes_entered,
           (unsigned long long)G.bytes_text, pct(G.bytes_text, G.bytes_entered), (unsigned long long)G.bytes_dir, pct(G.bytes_dir, G.bytes_entered),
           100.0 - pct(G.bytes_text + G.bytes_dir, G.bytes_entered), (unsigned long long)G.runs);
    uint64_t fbytes = 0, factive = 0;
    for (uint32_t i = 0; i < g_files.n; i += 1)
    {
        const File* f = g_files.v[i];
        if (f->digested && f != g_preamble)
        {
            fbytes += f->size;
            for (uint32_t r = 0; r <= f->dirs.n; r += 1)
            {
                if (f->run_active[r >> 6] >> (r & 63u) & 1u)
                {
                    const uint32_t a = r == 0 ? 0 : f->dirs.v[r - 1].end;
                    const uint32_t b = r < f->dirs.n ? f->dirs.v[r].off : f->size;
                    factive += b - a;
                }
            }
        }
    }
    printf("distinct_file_bytes %llu  text_bytes_active_in_some_instance %llu (%.1f%%)\n", (unsigned long long)fbytes, (unsigned long long)factive, pct(factive, fbytes));
    printf("== reads of macro state by the spine (main file onward)\n");
    printf("reads %llu  deftest %llu  value %llu  notmacro %llu  once %llu\n", (unsigned long long)G.reads, (unsigned long long)G.reads_deftest,
           (unsigned long long)G.reads_value, (unsigned long long)G.reads_notmacro, (unsigned long long)G.reads_once);
    printf("fact_written: never %llu (%.1f%%)  by_predefines_or_command_line %llu (%.1f%%)  inside_the_unit %llu (%.1f%%)\n", (unsigned long long)G.reads_never_written,
           pct(G.reads_never_written, G.reads), (unsigned long long)G.reads_preamble, pct(G.reads_preamble, G.reads), (unsigned long long)G.reads_other,
           pct(G.reads_other, G.reads));
    printf("== file transformers (an include replays when the same file was interpreted before under the same exposed facts)\n");
    printf("include_instances %llu\n", (unsigned long long)G.insts);
    printf("within_unit: replays %llu (%.1f%%)  events_replayed %llu (%.1f%% of events)  facts_checked %llu (%.2f a replay)  writes_applied %llu\n",
           (unsigned long long)G.inst_hit_tu, pct(G.inst_hit_tu, G.insts), (unsigned long long)G.ev_replay_tu, pct(G.ev_replay_tu, G.events), (unsigned long long)G.facts_tu,
           G.inst_hit_tu ? (double)G.facts_tu / (double)G.inst_hit_tu : 0.0, (unsigned long long)G.writes_replay_tu);
    printf("across_units: replays %llu (%.1f%%)  events_replayed %llu (%.1f%% of events)  facts_checked %llu (%.2f a replay, max %llu)  writes_applied %llu\n",
           (unsigned long long)G.inst_hit_batch, pct(G.inst_hit_batch, G.insts), (unsigned long long)G.ev_replay_batch, pct(G.ev_replay_batch, G.events),
           (unsigned long long)G.facts_batch, G.inst_hit_batch ? (double)G.facts_batch / (double)G.inst_hit_batch : 0.0, (unsigned long long)G.facts_max_batch,
           (unsigned long long)G.writes_replay_batch);
    printf("== rounds (a conditional's round is one more than the round of its context and of every write it read)\n");
    printf("max_round %u  hist", G.level_max);
    for (uint32_t k = 0; k < 64; k += 1)
    {
        if (G.level_hist[k])
        {
            printf(" %u:%llu", k, (unsigned long long)G.level_hist[k]);
        }
    }
    printf("\n");
    printf("== speculative chunks of the main file (cut at its interpreted directives; snapshot d chunks back)\n");
    for (uint32_t ki = 0; ki < NK; ki += 1)
    {
        printf("K=%u chunks %llu events %llu\n", g_chunk_k[ki], (unsigned long long)G.chunks[ki], (unsigned long long)G.chunk_ev[ki]);
        for (uint32_t di = 0; di < ND; di += 1)
        {
            char dn[16];
            if (g_chunk_d[di] == UINT32_MAX)
            {
                snprintf(dn, sizeof(dn), "start");
            }
            else
            {
                snprintf(dn, sizeof(dn), "%u", g_chunk_d[di]);
            }
            printf("  d=%s: chunks_wrong %llu (%.1f%%)  reads_wrong %llu  events_in_wrong_chunks %.1f%%  events_after_first_wrong_read %.1f%%\n", dn,
                   (unsigned long long)G.chunk_conf[ki][di], pct(G.chunk_conf[ki][di], G.chunks[ki]), (unsigned long long)G.reads_conf[ki][di],
                   pct(G.chunk_ev_conf[ki][di], G.chunk_ev[ki]), pct(G.chunk_ev_tail[ki][di], G.chunk_ev[ki]));
        }
    }
    printf("== versioned macro store\n");
    printf("macro_names %llu  versions %llu  one_version %llu (%.1f%%)  two %llu  three_or_more %llu\n", (unsigned long long)G.names_macro, (unsigned long long)G.versions,
           (unsigned long long)G.names_v1, pct(G.names_v1, G.names_macro), (unsigned long long)G.names_v2, (unsigned long long)G.names_v3p);
    printf("used_in_text %llu (%.1f%%)  used_by_conditionals %llu\n", (unsigned long long)G.names_used_text, pct(G.names_used_text, G.names_macro),
           (unsigned long long)G.names_used_cond);
    printf("== text side (top-level identifiers of active text runs)\n");
    printf("identifiers %llu  on_names_never_a_macro %llu (%.1f%%)  on_macro_names %llu\n", (unsigned long long)G.t_idents, (unsigned long long)G.occ_never,
           pct(G.occ_never, G.t_idents), (unsigned long long)G.occ_macro_names);
    printf("macro_uses %llu  object %llu  function %llu  function_name_without_paren %llu  dynamic_builtin %llu\n", (unsigned long long)G.t_macro_uses,
           (unsigned long long)G.t_obj_uses, (unsigned long long)G.t_fun_uses, (unsigned long long)G.t_fun_noparen, (unsigned long long)G.t_dyn_uses);
    printf("on_macro_names: single_version_names %llu (%.2f%%)  multi_version_names %llu (%.2f%%)\n", (unsigned long long)G.occ_single_write,
           pct(G.occ_single_write, G.occ_macro_names), (unsigned long long)G.occ_multi_write, pct(G.occ_multi_write, G.occ_macro_names));
    printf("lookup_equals_final_state %llu (%.2f%% of occurrences on macro names)  before_first_definition_or_while_undefined %llu occurrences on %llu names\n",
           (unsigned long long)G.occ_final_ok, pct(G.occ_final_ok, G.occ_macro_names), (unsigned long long)G.occ_before_def, (unsigned long long)G.names_before_def);
    printf("macro_uses_whose_expansion_can_reach: __COUNTER__ %llu  _Pragma %llu\n", (unsigned long long)G.t_uses_counter, (unsigned long long)G.t_uses_pragma);
    printf("invocations_not_closed_in_their_text_run %llu  function_names_at_a_run_end %llu\n", (unsigned long long)G.t_span_calls, (unsigned long long)G.t_pending_end);
    printf("== flattened templates (one a macro version while nothing its expansion consults changes)\n");
    printf("templates %llu for %llu uses (%.2f uses a template)  rebuilt_after_a_change %llu (%.3f%% of uses)\n", (unsigned long long)G.t_templates,
           (unsigned long long)G.t_macro_uses, G.t_templates ? (double)G.t_macro_uses / (double)G.t_templates : 0.0, (unsigned long long)G.t_reval_fail,
           pct(G.t_reval_fail, G.t_macro_uses));
    printf("names_consulted: mean %.2f a use, max %llu  reference_depth_by_use", G.t_macro_uses ? (double)G.t_clo_sum / (double)G.t_macro_uses : 0.0,
           (unsigned long long)G.t_clo_max);
    for (uint32_t k = 0; k < 16; k += 1)
    {
        if (G.t_depth_hist[k])
        {
            printf(" %u:%llu", k, (unsigned long long)G.t_depth_hist[k]);
        }
    }
    printf("\n");
}

// ---------------------------------------------------------------------------------------------------------
// Checks of the digest
// ---------------------------------------------------------------------------------------------------------

static bool dirs_equal(const Dir* a, uint32_t na, const Dir* b, uint32_t nb, const char* path, const char* what)
{
    bool ok = na == nb;
    if (!ok)
    {
        fprintf(stderr, "%s: %s: %u directives against %u\n", path, what, na, nb);
    }
    for (uint32_t i = 0; i < na && i < nb && ok; i += 1)
    {
        if (a[i].off != b[i].off || a[i].hash != b[i].hash || a[i].arg != b[i].arg || a[i].end != b[i].end || a[i].line != b[i].line || a[i].kind != b[i].kind ||
            a[i].simple != b[i].simple)
        {
            fprintf(stderr, "%s: %s: directive %u differs: off %u/%u hash %u/%u arg %u/%u end %u/%u line %u/%u kind %u/%u simple %u/%u\n", path, what, i, a[i].off, b[i].off,
                    a[i].hash, b[i].hash, a[i].arg, b[i].arg, a[i].end, b[i].end, a[i].line, b[i].line, a[i].kind, b[i].kind, a[i].simple, b[i].simple);
            ok = false;
        }
    }
    return ok;
}

static uint64_t g_vc_chunks, g_vc_comment_starts, g_vc_tail_bytes, g_vc_bytes, g_vc_unconverged;

// Scans the file in pieces of about `bytes` bytes, each from both states, and composes them left to right.
static bool verify_chunks(const File* f, uint32_t bytes)
{
    const uint32_t K = f->size / bytes + 1u;
    Masks m;
    masks_build(f->data, f->size, &m);
    const uint8_t* d = f->data;
    VEC(uint32_t) cuts = {0};
    vec_push(cuts, 0);
    for (uint32_t k = 1; k < K; k += 1)
    {
        uint32_t p = (uint32_t)((uint64_t)f->size * k / K);
        bool found = false;
        while (!found)
        {
            const uint32_t nl = mask_next(m.nl, p, f->size);
            if (nl >= f->size)
            {
                p = f->size;
                found = true;
            }
            else if ((nl >= 1 && d[nl - 1] == '\\') || (nl >= 2 && d[nl - 1] == '\r' && d[nl - 2] == '\\'))
            {
                p = nl + 1;
            }
            else
            {
                p = nl + 1;
                found = true;
            }
        }
        if (p > cuts.v[cuts.n - 1] && p < f->size)
        {
            vec_push(cuts, p);
        }
    }
    const uint32_t nc = cuts.n;
    vec_push(cuts, f->size);
    Scan* A = calloc(nc, sizeof(Scan));
    Scan* B = calloc(nc, sizeof(Scan));
    for (uint32_t k = 0; k < nc; k += 1)
    {
        scan_range(d, &m, cuts.v[k], cuts.v[k + 1], S_CODE, &A[k]);
        scan_range(d, &m, cuts.v[k], cuts.v[k + 1], S_COMMENT, &B[k]);
    }
    DirVec out = {0};
    uint32_t state = S_CODE;
    uint32_t ctx = CTX_TEXT;
    uint32_t lstart = 0;
    uint32_t open_dir = UINT32_MAX;
    uint32_t line_base = 0;
    for (uint32_t k = 0; k < nc; k += 1)
    {
        const Scan* s = state == S_CODE ? &A[k] : &B[k];
        g_vc_chunks += 1;
        g_vc_bytes += cuts.v[k + 1] - cuts.v[k];
        if (state == S_COMMENT)
        {
            g_vc_comment_starts += 1;
            g_vc_tail_bytes += s->tail_end - cuts.v[k];
            // Does the comment hypothesis rejoin the code hypothesis after its first L-line?
            bool same = true;
            uint32_t ai = 0;
            while (ai < A[k].dirs.n && A[k].dirs.v[ai].off < s->tail_end)
            {
                if (A[k].dirs.v[ai].end > s->tail_end)
                {
                    same = false;
                }
                ai += 1;
            }
            same = same && (A[k].dirs.n - ai == s->dirs.n) && A[k].end_state == s->end_state;
            for (uint32_t q = 0; q < s->dirs.n && same; q += 1)
            {
                same = A[k].dirs.v[ai + q].off == s->dirs.v[q].off && A[k].dirs.v[ai + q].end == s->dirs.v[q].end;
            }
            if (!same)
            {
                g_vc_unconverged += 1;
            }
            if (s->tail_closed)
            {
                if (ctx == CTX_BLANK && s->tail_has_dir)
                {
                    Dir dd = s->tail_dir;
                    dd.off = lstart;
                    dd.line += line_base;
                    vec_push(out, dd);
                    ctx = CTX_DIR;
                    open_dir = out.n - 1;
                }
                else if (ctx == CTX_BLANK && !s->tail_blank)
                {
                    ctx = CTX_TEXT;
                }
                if (ctx == CTX_DIR && open_dir != UINT32_MAX)
                {
                    out.v[open_dir].end = s->tail_end;
                }
                if (!s->tail_open)
                {
                    open_dir = UINT32_MAX;
                }
            }
            else if (ctx == CTX_DIR && open_dir != UINT32_MAX)
            {
                out.v[open_dir].end = cuts.v[k + 1];
            }
        }
        for (uint32_t q = 0; q < s->dirs.n; q += 1)
        {
            Dir dd = s->dirs.v[q];
            dd.line += line_base;
            vec_push(out, dd);
        }
        if (s->end_state == S_COMMENT && s->end_ctx != CTX_INHERIT)
        {
            ctx = s->end_ctx;
            lstart = s->end_lstart;
            open_dir = ctx == CTX_DIR ? out.n - 1 : UINT32_MAX;
        }
        state = s->end_state;
        line_base += s->lines;
    }
    const bool ok = dirs_equal(out.v, out.n, f->dirs.v, f->dirs.n, f->path, "chunks");
    for (uint32_t k = 0; k < nc; k += 1)
    {
        vec_free(A[k].dirs);
        vec_free(B[k].dirs);
    }
    free(A);
    free(B);
    vec_free(out);
    vec_free(cuts);
    masks_free(&m);
    return ok;
}

static bool verify_reference(const File* f)
{
    DirVec ref = {0};
    scan_reference(f->data, f->size, &ref);
    const bool ok = dirs_equal(f->dirs.v, f->dirs.n, ref.v, ref.n, f->path, "reference");
    vec_free(ref);
    return ok;
}

// ---------------------------------------------------------------------------------------------------------
// Driver
// ---------------------------------------------------------------------------------------------------------

static void load_has(const char* path)
{
    FILE* fp = fopen(path, "r");
    if (fp)
    {
        char line[1024];
        while (fgets(line, sizeof(line), fp))
        {
            // "<builtin> <operand> <value>"
            char* sp1 = strchr(line, ' ');
            char* sp2 = sp1 ? strrchr(line, ' ') : NULL;
            if (sp1 && sp2 && sp2 > sp1)
            {
                *sp2 = 0;
                vec_push(g_has_keys, strdup(line));
                vec_push(g_has_vals, atoi(sp2 + 1));
            }
        }
        fclose(fp);
    }
}

typedef VEC(char) CharVec;
static void buf_add(CharVec* b, const char* s, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        vec_push(*b, s[i]);
    }
}

static void dump_macros(Ctx* c, const char* path)
{
    FILE* fp = fopen(path, "w");
    if (!fp)
    {
        die("cannot write %s", path);
    }
    for (uint32_t i = 1; i < c->nnames; i += 1)
    {
        const Name* nm = &c->names[i];
        if (nm->mac >= 0)
        {
            const Macro* m = &c->macros.v[nm->mac];
            fprintf(fp, "%.*s", (int)nm->len, (const char*)nm->s);
            if (m->funlike)
            {
                fputc('(', fp);
                for (uint32_t q = 0; q < m->nparams; q += 1)
                {
                    const bool va = m->variadic && q + 1u == m->nparams;
                    if (q)
                    {
                        fputc(',', fp);
                    }
                    if (va && m->params[q] == c->n_va_args)
                    {
                        fputs("...", fp);
                    }
                    else
                    {
                        fprintf(fp, "%.*s%s", (int)c->names[m->params[q]].len, (const char*)c->names[m->params[q]].s, va ? "..." : "");
                    }
                }
                fputc(')', fp);
            }
            fputc(' ', fp);
            for (uint32_t k = 0; k < m->nbody; k += 1)
            {
                if (k && (m->body[k].flags & F_SPACE))
                {
                    fputc(' ', fp);
                }
                fwrite(m->body[k].p, 1, m->body[k].len, fp);
            }
            fputc('\n', fp);
        }
    }
    fclose(fp);
}

// Every file that some #include with a literal operand names, from the inputs on, whatever the conditionals say:
// what a digest stage that runs ahead of the spine would read.
static void closure_census(const char* const* inputs, uint32_t n)
{
    VEC(File*) stack = {0};
    uint64_t files = 0, bytes = 0, entered_files = 0, entered_bytes = 0, missing = 0, computed = 0, dirs = 0;
    for (uint32_t i = 0; i < n; i += 1)
    {
        File* f = file_open(inputs[i], -1);
        if (f && !f->closure_seen)
        {
            f->closure_seen = true;
            vec_push(stack, f);
        }
    }
    while (stack.n)
    {
        File* f = stack.v[--stack.n];
        file_digest(f);
        files += 1;
        bytes += f->size;
        dirs += f->dirs.n;
        if (f->instances)
        {
            entered_files += 1;
            entered_bytes += f->size;
        }
        for (uint32_t k = 0; k < f->dirs.n; k += 1)
        {
            const Dir* d = &f->dirs.v[k];
            if (d->kind == D_INCLUDE || d->kind == D_INCLUDE_NEXT || d->kind == D_IMPORT)
            {
                const uint8_t* p = f->data;
                uint32_t i = d->arg;
                while (i < d->end && (p[i] == ' ' || p[i] == '\t'))
                {
                    i += 1;
                }
                if (i < d->end && (p[i] == '"' || p[i] == '<'))
                {
                    const uint8_t q = p[i] == '"' ? '"' : '>';
                    uint32_t j = i + 1;
                    while (j < d->end && p[j] != q && p[j] != '\n')
                    {
                        j += 1;
                    }
                    File* inc = (j < d->end && p[j] == q) ? resolve_include(f, p + i + 1, j - i - 1, q == '>', d->kind == D_INCLUDE_NEXT) : NULL;
                    if (!inc)
                    {
                        missing += 1;
                    }
                    else if (!inc->closure_seen)
                    {
                        inc->closure_seen = true;
                        vec_push(stack, inc);
                    }
                }
                else
                {
                    computed += 1;
                }
            }
        }
    }
    printf("== include closure (every literal #include from the inputs on, whatever the conditionals say)\n");
    printf("files %llu  bytes %llu  directives %llu  of_which_the_units_entered: files %llu (%.1f%%)  bytes %llu (%.1f%%)  include_lines_naming_no_file %llu  computed_operands %llu\n",
           (unsigned long long)files, (unsigned long long)bytes, (unsigned long long)dirs, (unsigned long long)entered_files, pct(entered_files, files),
           (unsigned long long)entered_bytes, pct(entered_bytes, bytes), (unsigned long long)missing, (unsigned long long)computed);
    vec_free(stack);
}

int main(int argc, char** argv)
{
    kind_init();
    // Keep freed memory mapped: a unit's tables reuse the previous unit's pages, as a compiler's arenas do.
    mallopt(M_TRIM_THRESHOLD, 1 << 30);
    mallopt(M_MMAP_THRESHOLD, 1 << 30);
    VEC(const char*) inputs = {0};
    CharVec pre = {0};
    VEC(SearchDir) isystem = {0};
    VEC(SearchDir) defaults = {0};
    const char* predef = NULL;
    const char* has_out = NULL;
    const char* dump_m = NULL;
    const char* dump_i = NULL;
    bool nostdinc = false;
    bool do_census = false;
    bool do_verify = false;
    uint32_t verify_k = 0;
    uint32_t bench = 0;
    CharVec cmdline = {0};
    for (int i = 1; i < argc; i += 1)
    {
        const char* a = argv[i];
        if (strncmp(a, "-I", 2) == 0)
        {
            SearchDir sd;
            sd.path = strdup(a[2] ? a + 2 : argv[++i]);
            vec_push(g_search, sd);
        }
        else if (strcmp(a, "-isystem") == 0)
        {
            SearchDir sd;
            sd.path = strdup(argv[++i]);
            vec_push(isystem, sd);
        }
        else if (strcmp(a, "--sysdir") == 0)
        {
            SearchDir sd;
            sd.path = strdup(argv[++i]);
            vec_push(defaults, sd);
        }
        else if (strncmp(a, "-D", 2) == 0)
        {
            const char* def = a[2] ? a + 2 : argv[++i];
            const char* eq = strchr(def, '=');
            buf_add(&cmdline, "#define ", 8);
            if (eq)
            {
                buf_add(&cmdline, def, (size_t)(eq - def));
                buf_add(&cmdline, " ", 1);
                buf_add(&cmdline, eq + 1, strlen(eq + 1));
            }
            else
            {
                buf_add(&cmdline, def, strlen(def));
                buf_add(&cmdline, " 1", 2);
            }
            buf_add(&cmdline, "\n", 1);
        }
        else if (strncmp(a, "-U", 2) == 0)
        {
            const char* def = a[2] ? a + 2 : argv[++i];
            buf_add(&cmdline, "#undef ", 7);
            buf_add(&cmdline, def, strlen(def));
            buf_add(&cmdline, "\n", 1);
        }
        else if (strcmp(a, "-nostdinc") == 0)
        {
            nostdinc = true;
        }
        else if (strcmp(a, "--predef") == 0)
        {
            predef = argv[++i];
        }
        else if (strcmp(a, "--has") == 0)
        {
            load_has(argv[++i]);
        }
        else if (strcmp(a, "--has-out") == 0)
        {
            has_out = argv[++i];
        }
        else if (strcmp(a, "--dump-macros") == 0)
        {
            dump_m = argv[++i];
        }
        else if (strcmp(a, "--dump-includes") == 0)
        {
            dump_i = argv[++i];
        }
        else if (strcmp(a, "--census") == 0)
        {
            do_census = true;
        }
        else if (strcmp(a, "--verify-digest") == 0)
        {
            do_verify = true;
        }
        else if (strcmp(a, "--verify-chunks") == 0)
        {
            verify_k = (uint32_t)atoi(argv[++i]);
        }
        else if (strcmp(a, "--bench") == 0)
        {
            bench = (uint32_t)atoi(argv[++i]);
        }
        else if (strcmp(a, "-v") == 0)
        {
            g_verbose = true;
        }
        else if (strcmp(a, "-o") == 0 || strcmp(a, "-x") == 0)
        {
            i += 1;
        }
        else if (strcmp(a, "--list") == 0)
        {
            FILE* fp = fopen(argv[++i], "r");
            if (!fp)
            {
                die("cannot read %s", argv[i]);
            }
            char line[4096];
            while (fgets(line, sizeof(line), fp))
            {
                line[strcspn(line, "\n")] = 0;
                if (line[0])
                {
                    vec_push(inputs, strdup(line));
                }
            }
            fclose(fp);
        }
        else if (a[0] == '-')
        {
            // -c, -w, -O0, -std=..., -ffreestanding, -mcx16: no effect on the spine beyond the predefines given.
        }
        else
        {
            vec_push(inputs, a);
        }
    }
    for (uint32_t i = 0; i < isystem.n; i += 1)
    {
        vec_push(g_search, isystem.v[i]);
    }
    if (!nostdinc)
    {
        for (uint32_t i = 0; i < defaults.n; i += 1)
        {
            vec_push(g_search, defaults.v[i]);
        }
    }
    if (predef)
    {
        FILE* fp = fopen(predef, "r");
        if (!fp)
        {
            die("cannot read %s", predef);
        }
        char line[8192];
        while (fgets(line, sizeof(line), fp))
        {
            buf_add(&pre, line, strlen(line));
        }
        fclose(fp);
    }
    buf_add(&pre, cmdline.v, cmdline.n);
    g_preamble = calloc(1, sizeof(File));
    g_preamble->size = pre.n;
    g_preamble->data = xmalloc((size_t)pre.n + 192u);
    memcpy(g_preamble->data, pre.v, pre.n);
    memset(g_preamble->data + pre.n, 0, 192);
    g_preamble->path = strdup("<built-in>");
    g_preamble->found_idx = -1;
    g_preamble->id = g_files.n;
    g_preamble->dev = (dev_t)-1;
    g_preamble->ino = (ino_t)-1;
    vec_push(g_files, g_preamble);
    perf_open();
    ctx_init(&g_gctx, false);

    int rc = 0;
    uint64_t total_events = 0;
    for (uint32_t i = 0; i < inputs.n; i += 1)
    {
        Ctx c;
        ctx_init(&c, true);
        KeySet memo_tu = {0};
        if (!run_tu(&c, inputs.v[i], &memo_tu))
        {
            rc = 1;
        }
        else
        {
            census_tu(&c);
            total_events += c.n_events;
            if (dump_m && i + 1 == inputs.n)
            {
                dump_macros(&c, dump_m);
            }
            if (dump_i && i + 1 == inputs.n)
            {
                FILE* fp = fopen(dump_i, "w");
                bool* seen = calloc(g_files.n + 1u, 1);
                for (uint32_t k = 0; k < c.insts.n; k += 1)
                {
                    const File* f = c.insts.v[k].f;
                    if (f != g_preamble && f != c.main_file && !seen[f->id])
                    {
                        seen[f->id] = true;
                        fprintf(fp, "%s\n", f->path);
                    }
                }
                free(seen);
                fclose(fp);
            }
        }
        free(memo_tu.v);
        ctx_free(&c);
    }
    if (do_census)
    {
        census_print();
    }
    if (has_out && g_has_unknown.n)
    {
        FILE* fp = fopen(has_out, "w");
        for (uint32_t i = 0; i < g_has_unknown.n; i += 1)
        {
            fprintf(fp, "%s\n", g_has_unknown.v[i]);
        }
        fclose(fp);
    }
    if (do_verify || verify_k)
    {
        uint32_t bad = 0;
        uint64_t ndirs = 0;
        for (uint32_t i = 0; i < g_files.n; i += 1)
        {
            const File* f = g_files.v[i];
            if (f->digested)
            {
                ndirs += f->dirs.n;
                if (do_verify && !verify_reference(f))
                {
                    bad += 1;
                }
                if (verify_k && !verify_chunks(f, verify_k))
                {
                    bad += 1;
                }
            }
        }
        printf("== digest checks\nfiles %llu  directives %llu  failures %u\n", (unsigned long long)g_digest_files, (unsigned long long)ndirs, bad);
        if (verify_k)
        {
            printf("pieces %llu of %llu bytes mean; started_in_a_comment %llu (%.2f%%); bytes_scanned_under_both_states_before_rejoining %llu (%.4f%% of bytes); "
                   "did_not_rejoin_after_first_line %llu\n",
                   (unsigned long long)g_vc_chunks, (unsigned long long)(g_vc_chunks ? g_vc_bytes / g_vc_chunks : 0), (unsigned long long)g_vc_comment_starts,
                   pct(g_vc_comment_starts, g_vc_chunks), (unsigned long long)g_vc_tail_bytes, pct(g_vc_tail_bytes, g_vc_bytes), (unsigned long long)g_vc_unconverged);
        }
        if (bad)
        {
            rc = 1;
        }
    }
    if (bench)
    {
        // The digest of every file seen, masks alone and masks plus tables; then the spine over built digests.
        uint64_t bytes = 0, lines = 0, ev_lines = 0, ndirs = 0;
        for (uint32_t i = 0; i < g_files.n; i += 1)
        {
            if (g_files.v[i]->digested)
            {
                bytes += g_files.v[i]->size;
                lines += g_files.v[i]->lines;
                ev_lines += g_files.v[i]->event_lines;
                ndirs += g_files.v[i]->dirs.n;
            }
        }
        uint64_t sink = 0;
        Stamp best_m = {~UINT64_C(0), 0, 0, 0}, best_d = {~UINT64_C(0), 0, 0, 0}, best_s = {~UINT64_C(0), 0, 0, 0}, first_s = {0, 0, 0, 0};
        uint64_t cached_dirs = 0, cached_toks = 0;
        first_s.cyc = ~UINT64_C(0);
        for (uint32_t r = 0; r < bench; r += 1)
        {
            const Stamp t0 = stamp_now();
            for (uint32_t i = 0; i < g_files.n; i += 1)
            {
                const File* f = g_files.v[i];
                if (f->digested)
                {
                    Masks m;
                    masks_build(f->data, f->size, &m);
                    sink += m.nl[0];
                    masks_free(&m);
                }
            }
            const Stamp t1 = stamp_now();
            for (uint32_t i = 0; i < g_files.n; i += 1)
            {
                const File* f = g_files.v[i];
                if (f->digested)
                {
                    Masks m;
                    masks_build(f->data, f->size, &m);
                    Scan sc;
                    scan_range(f->data, &m, 0, f->size, S_CODE, &sc);
                    scan_link(&sc.dirs);
                    digest_names(f->data, &sc.dirs);
                    sink += sc.dirs.n;
                    vec_free(sc.dirs);
                    masks_free(&m);
                }
            }
            const Stamp td = stamp_now();
            // The spine twice: once with the files' directive tokens dropped (it tokenizes those it needs), once with them.
            for (uint32_t i = 0; i < g_files.n; i += 1)
            {
                File* f = g_files.v[i];
                if (f->cache)
                {
                    vec_free(f->cache->toks);
                    free(f->cache->off);
                    free(f->cache->n);
                    free(f->cache);
                    f->cache = NULL;
                }
            }
            const Stamp tc0 = stamp_now();
            for (uint32_t i = 0; i < inputs.n; i += 1)
            {
                Ctx c;
                ctx_init(&c, false);
                KeySet memo_tu = {0};
                run_tu(&c, inputs.v[i], &memo_tu);
                sink += c.n_events;
                free(memo_tu.v);
                ctx_free(&c);
            }
            const Stamp tc1 = stamp_now();
            if (tc1.cyc - tc0.cyc < first_s.cyc)
            {
                first_s.cyc = tc1.cyc - tc0.cyc;
                first_s.ins = tc1.ins - tc0.ins;
                first_s.ns = tc1.ns - tc0.ns;
                first_s.bm = tc1.bm - tc0.bm;
            }
            const Stamp t2 = stamp_now();
            for (uint32_t i = 0; i < inputs.n; i += 1)
            {
                Ctx c;
                ctx_init(&c, false);
                KeySet memo_tu = {0};
                run_tu(&c, inputs.v[i], &memo_tu);
                sink += c.n_events;
                free(memo_tu.v);
                ctx_free(&c);
            }
            const Stamp t3 = stamp_now();
            if (t1.cyc - t0.cyc < best_m.cyc)
            {
                best_m.cyc = t1.cyc - t0.cyc;
                best_m.ins = t1.ins - t0.ins;
                best_m.ns = t1.ns - t0.ns;
                best_m.bm = t1.bm - t0.bm;
            }
            if (td.cyc - t1.cyc < best_d.cyc)
            {
                best_d.cyc = td.cyc - t1.cyc;
                best_d.ins = td.ins - t1.ins;
                best_d.ns = td.ns - t1.ns;
                best_d.bm = td.bm - t1.bm;
            }
            if (t3.cyc - t2.cyc < best_s.cyc)
            {
                best_s.cyc = t3.cyc - t2.cyc;
                best_s.ins = t3.ins - t2.ins;
                best_s.ns = t3.ns - t2.ns;
                best_s.bm = t3.bm - t2.bm;
            }
        }
        for (uint32_t i = 0; i < g_files.n; i += 1)
        {
            const File* f = g_files.v[i];
            if (f->cache)
            {
                cached_toks += f->cache->toks.n;
                for (uint32_t k = 0; k < f->dirs.n; k += 1)
                {
                    cached_dirs += f->cache->off[k] != UINT32_MAX;
                }
            }
        }
        printf("== timing (best of %u; user cycles, instructions and branch misses of this thread)\n", bench);
        printf("distinct_bytes %llu  lines %llu  event_lines %llu (%.1f%%)  directives %llu  spine_events %llu  sink %llu\n", (unsigned long long)bytes,
               (unsigned long long)lines, (unsigned long long)ev_lines, pct(ev_lines, lines), (unsigned long long)ndirs, (unsigned long long)total_events,
               (unsigned long long)sink);
        printf("masks: %llu cycles (%.3f c/B)  %llu instructions (%.3f i/B)  %llu branch misses  %.3f ms\n", (unsigned long long)best_m.cyc, (double)best_m.cyc / (double)bytes,
               (unsigned long long)best_m.ins, (double)best_m.ins / (double)bytes, (unsigned long long)best_m.bm, (double)best_m.ns / 1e6);
        printf("digest (masks, directive table, links, names): %llu cycles (%.3f c/B)  %llu instructions (%.3f i/B)  %llu branch misses (%.2f a directive)  %.3f ms\n",
               (unsigned long long)best_d.cyc, (double)best_d.cyc / (double)bytes, (unsigned long long)best_d.ins, (double)best_d.ins / (double)bytes,
               (unsigned long long)best_d.bm, ndirs ? (double)best_d.bm / (double)ndirs : 0.0, (double)best_d.ns / 1e6);
        printf("spine, tokenizing the %llu directives (%llu tokens) whose operands it reads: %llu cycles (%.1f a directive event)  %llu instructions (%.1f)  %llu branch misses (%.2f)  %.3f ms\n",
               (unsigned long long)cached_dirs, (unsigned long long)cached_toks, (unsigned long long)first_s.cyc,
               total_events ? (double)first_s.cyc / (double)total_events : 0.0, (unsigned long long)first_s.ins,
               total_events ? (double)first_s.ins / (double)total_events : 0.0, (unsigned long long)first_s.bm,
               total_events ? (double)first_s.bm / (double)total_events : 0.0, (double)first_s.ns / 1e6);
        printf("spine, those tokens kept in the files' digests: %llu cycles (%.1f a directive event)  %llu instructions (%.1f)  %llu branch misses (%.2f)  %.3f ms\n",
               (unsigned long long)best_s.cyc, total_events ? (double)best_s.cyc / (double)total_events : 0.0, (unsigned long long)best_s.ins,
               total_events ? (double)best_s.ins / (double)total_events : 0.0, (unsigned long long)best_s.bm,
               total_events ? (double)best_s.bm / (double)total_events : 0.0, (double)best_s.ns / 1e6);
    }
    if (do_census)
    {
        closure_census(inputs.v, inputs.n);
    }
    return rc;
}
