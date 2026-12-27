// Production text stage. The plain implementation is a separate test binary dependency.
#include "text.h"
#include <immintrin.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

const char* const t_label[T_LIMIT] = {"end",
                                      "name",
                                      "integer",
                                      "character",
                                      "string",
                                      "real",
#define T_OP(A, B) B,
                                      T_SYMBOLS(T_OP)
#undef T_OP
#define T_WORD(A, B) #B,
                                          T_WORDS(T_WORD)
#undef T_WORD
};
const char* const t_error[] = {"ok",    "illegal byte", "name too long", "second semicolon", "character",
                               "quote", "escape",       "number",        "number overflow",  "capacity"};

void t_free(Tokens* t)
{
    free(t->kind);
    free(t->off);
    free(t->id);
    *t = (Tokens){0};
}

bool t_prepare(Tokens* t, uint32_t length)
{
    bool ok = length < UINT32_MAX - 256;
    if (ok && length + 64 > t->capacity)
    {
        t_free(t);
        size_t n = (size_t)length + 64;
        t->kind = malloc(n);
        t->off = malloc(n * sizeof(*t->off));
        t->id = malloc(n * sizeof(*t->id));
        ok = t->kind && t->off && t->id;
        if (ok)
        {
            t->capacity = n;
        }
        else
        {
            t_free(t);
        }
    }
    t->count = 0;
    t->fault = ok ? UINT32_MAX : 0;
    t->error = ok ? TX_OK : TX_SPACE;
    return ok;
}

static void problem(Tokens* t, int error, uint32_t at)
{
    if (at < t->fault)
    {
        t->error = error;
        t->fault = at;
    }
}
static int hexval(uint8_t c)
{
    unsigned v = (c | 32) - 'a';
    return c >= '0' && c <= '9' ? c - '0' : v < 6 ? (int)v + 10 : 16;
}

// Up to sixteen decimal digits fit in u64 without an overflow test.
// Reuse the spelling already loaded for the interner. Right-justify
// the digits and combine adjacent decimal pairs, then groups of four.
static inline bool decimal(TEntry* e, __m256i key)
{
    __m128i x = _mm_sub_epi8(_mm256_castsi256_si128(key), _mm_set1_epi8('0'));
    unsigned bad = _mm_cmpgt_epu8_mask(x, _mm_set1_epi8(9));
    unsigned n = e->length;
    bool ok = n <= 16 && !(bad & _bzhi_u32(65535, n));
    if (ok)
    {
        const __m128i column = _mm_setr_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        __m128i digits = _mm_shuffle_epi8(x, _mm_add_epi8(column, _mm_set1_epi8((int)n - 16)));
        __m128i pairs = _mm_maddubs_epi16(digits, _mm_set1_epi16(0x010a));
        __m128i groups = _mm_madd_epi16(pairs, _mm_set1_epi32(0x00010064));
        __m128i packed = _mm_packus_epi32(groups, _mm_setzero_si128());
        __m128i halves = _mm_madd_epi16(packed, _mm_set1_epi32(0x00012710));
        e->value = (uint64_t)_mm_cvtsi128_si32(halves) * 100000000 + _mm_extract_epi32(halves, 1);
    }
    return ok;
}

static int number(TEntry* e)
{
    const uint8_t* s = e->spelling;
    unsigned n = e->length;
    unsigned a = 0, base = 10;
    uint64_t value = 0;
    bool overflow = false;
    int error = TX_OK;
    if (n >= 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'o' || s[1] == 'b'))
    {
        base = s[1] == 'x' ? 16 : s[1] == 'o' ? 8 : 2;
        a = 2;
    }
    bool dot = false, exp = false, digit = false;
    for (unsigned i = a; i < n && !error; ++i)
    {
        uint8_t c = s[i];
        unsigned d = hexval(c);
        if (d < base)
        {
            digit = true;
            overflow |= value > (UINT64_MAX - d) / base;
            value = value * base + d;
        }
        else if (c == '_' && digit)
        {
            digit = false;
        }
        else if (base == 10 && digit && !exp && (c == 'e' || c == 'E' || (c == '.' && !dot)))
        {
            dot |= c == '.';
            exp = c != '.';
            if (exp && i + 1 < n && (s[i + 1] == '+' || s[i + 1] == '-'))
            {
                i++;
            }
            digit = false;
        }
        else
        {
            error = TX_NUMBER;
        }
    }
    if (!digit)
    {
        error = TX_NUMBER;
    }
    if (!error && (dot || exp))
    {
        char small[128];
        char* b = n < sizeof(small) ? small : malloc((size_t)n + 1);
        if (b)
        {
            unsigned k = 0;
            for (unsigned j = 0; j < n; ++j)
            {
                if (s[j] != '_')
                {
                    b[k++] = s[j];
                }
            }
            b[k] = 0;
            double v = strtod(b, NULL);
            memcpy(&value, &v, sizeof(v));
            e->kind = T_REAL;
            if (b != small)
            {
                free(b);
            }
        }
        else
        {
            error = TX_SPACE;
        }
    }
    else if (!error && overflow)
    {
        error = TX_OVERFLOW;
    }
    e->value = value;
    return error;
}

static uint32_t escaped(const uint8_t* s, unsigned n, unsigned* offset, int* err)
{
    unsigned p = *offset;
    uint32_t v = 0;
    int error = TX_OK;
    if (p >= n)
    {
        error = TX_ESCAPE;
    }
    else
    {
        uint8_t c = s[p++];
        switch (c)
        {
            case 'q':
                v = '"';
                break;
            case 'n':
                v = '\n';
                break;
            case 't':
                v = '\t';
                break;
            case 'r':
                v = '\r';
                break;
            case '0':
                v = 0;
                break;
            case '/':
            case '\\':
                v = c;
                break;
            case 'x':
                if (n - p < 2 || hexval(s[p]) == 16 || hexval(s[p + 1]) == 16)
                {
                    error = TX_ESCAPE;
                }
                else
                {
                    v = hexval(s[p]) * 16 + hexval(s[p + 1]);
                    p += 2;
                }
                break;
            case 'u':
                if (p < n && s[p++] == '{')
                {
                    unsigned start = p;
                    while (p < n && p - start < 6 && hexval(s[p]) < 16)
                    {
                        v = v * 16 + hexval(s[p++]);
                    }
                    if (p == start || p >= n || s[p++] != '}' || v > 0x10ffff || (v >= 0xd800 && v < 0xe000))
                    {
                        error = TX_ESCAPE;
                    }
                }
                else
                {
                    error = TX_ESCAPE;
                }
                break;
            default:
                error = TX_ESCAPE;
                break;
        }
    }
    *offset = p;
    *err = error;
    return v;
}

static unsigned literal(Tokens* t, const uint8_t* s, unsigned n, unsigned at, unsigned k, uint64_t* value)
{
    unsigned p = at + 1;
    int error = TX_OK;
    if (k == T_CHAR)
    {
        if (p == n || s[p] == '"' || s[p] == '\n' || s[p] >= 128)
        {
            error = TX_CHAR;
        }
        else
        {
            uint8_t c = s[p++];
            *value = c == '\\' ? escaped(s, n, &p, &error) : c;
            if (!error && (p == n || s[p++] != '\''))
            {
                error = TX_CHAR;
            }
        }
    }
    else
    {
        // The vector prefix XOR finds boundaries. Check the contents only
        // at the opening quote. In particular a comment may hide a closer.
        while (p < n && !error && s[p] != '"')
        {
            uint8_t c = s[p++];
            if (c == '\n' || (c == '/' && p < n && s[p] == '/' && (s[p - 2] == ' ' || s[p - 2] == '\t' || s[p - 2] == '\r')))
            {
                error = TX_STRING;
            }
            else if (c == '\\')
            {
                escaped(s, n, &p, &error);
            }
        }
        if (!error && (p == n || s[p++] != '"'))
        {
            error = TX_STRING;
        }
    }
    if (error)
    {
        problem(t, error, at);
    }
    return p;
}

void t_release(TNames* names)
{
    free(names->entry);
    free(names->slots);
    free(names->keys);
    *names = (TNames){0};
}

static inline __m256i key32(const uint8_t* s, unsigned len)
{
    return _mm256_maskz_loadu_epi8(_bzhi_u32(UINT32_MAX, len > 32 ? 32 : len), s);
}

static inline uint32_t keyhash(__m256i key)
{
    __m128i x = _mm_xor_si128(_mm256_castsi256_si128(key), _mm256_extracti128_si256(key, 1));
    x = _mm_aesenc_si128(x, _mm_setzero_si128());
    return (uint32_t)_mm_cvtsi128_si32(_mm_aesenc_si128(x, _mm_setzero_si128()));
}

static uint32_t spelling_hash(__m256i key, const uint8_t* spelling, unsigned n)
{
    uint32_t h = keyhash(key);
    if (n > 32)
    {
        h = h * 0x9e3779b9u + keyhash(_mm256_loadu_si256((const __m256i_u*)(spelling + n - 32)));
    }
    return h;
}

static bool allocate(TNames* names, unsigned slots)
{
    uint32_t* ids = calloc(slots, sizeof(*ids));
    void* keys = names->keys;
    TEntry* items = calloc(slots, sizeof(*items));
    bool ok = ids && keys && items;
    if (ok)
    {
        if (names->count)
        {
            memcpy(items, names->entry, names->count * sizeof(*items));
        }
        for (unsigned id = T_CODE; id < names->count; ++id)
        {
            TEntry* e = &items[id];
            __m256i key = key32(e->spelling, e->length);
            unsigned p = spelling_hash(key, e->spelling, e->length) & (slots - 1);
            while (ids[p])
            {
                p = (p + 1) & (slots - 1);
            }
            ids[p] = id;
        }
        unsigned count = names->count;
        free(names->entry);
        free(names->slots);
        *names = (TNames){items, count, slots, ids, keys, slots - 1};
    }
    else
    {
        free(ids);
        free(items);
    }
    return ok;
}

// A direct-mapped cache for nonempty words up to 27 bytes. They cannot
// contain NUL, so the zero-padded spelling is an exact key. Store kind
// and 32-bit ID in the remaining five bytes. Only misses do a full probe.
static __attribute__((noinline)) unsigned insert(TNames* names, Tokens* t, const uint8_t* s, unsigned at, unsigned len, unsigned kind, uint64_t value)
{
    int error = TX_OK;
    unsigned result = 0;
    if (kind == T_NAME && len > 63)
    {
        error = TX_NAME;
    }
    else if (names->count >= names->capacity * 3ull / 4 && (names->capacity > UINT32_MAX / 2 || !allocate(names, 2 * names->capacity)))
    {
        error = TX_SPACE;
    }
    else
    {
        __m256i key = key32(s, len);
        unsigned hash = spelling_hash(key, s, len);
        unsigned p = hash & names->mask;
        while (names->slots[p])
        {
            TEntry* e = names->entry + names->slots[p];
            if (len == e->length && !memcmp(e->spelling, s, len))
            {
                result = names->slots[p];
                break;
            }
            p = (p + 1) & names->mask;
        }
        if (!result)
        {
            TEntry e = {s, value, len, kind};
            if (kind == T_NUM && !decimal(&e, key))
            {
                error = number(&e);
            }
            if (!error)
            {
                result = names->count++;
                names->entry[result] = e;
                names->slots[p] = result;
            }
        }
        if (result && len <= 27 && kind != T_STRING && kind != T_CHAR)
        {
            key = _mm256_insert_epi8(key, names->entry[result].kind, 27);
            key = _mm256_insert_epi32(key, result, 7);
            _mm256_storeu_si256((__m256i_u*)names->keys + (hash & (T_HOT - 1)), key);
        }
    }
    if (error)
    {
        problem(t, error, at);
    }
    return result;
}

bool t_init(TNames* names)
{
    *names = (TNames){0};
    // Do not straddle cache lines in the common 32-byte probe.
    names->keys = aligned_alloc(64, T_HOT * 32);
    if (names->keys)
    {
        memset(names->keys, 0, T_HOT * 32);
    }
    bool ok = allocate(names, 65536);
    if (ok)
    {
        names->count = T_CODE;
        for (unsigned k = T_CODE; k < T_LIMIT && ok; ++k)
        {
            const char* s = t_label[k];
            ok = insert(names, NULL, (const uint8_t*)s, 0, strlen(s), k, 0) == k;
        }
    }
    return ok;
}

enum
{
    TILE = 8192
};
typedef struct Batch Batch;
struct Batch
{
    // The usual case needs only the low byte of the first position after
    // a word. A word covering an entire block also gets an absolute end.
    uint8_t end[TILE + 128];
    uint16_t target[TILE + 128];
    unsigned heads, used;
    struct
    {
        uint32_t ordinal, offset;
    } wide[TILE / 64 + 4];
    unsigned across;
    unsigned words;
    unsigned done;
    bool long_word;
};

// Keep exceptional spellings out of the dense lookup loop.
static __attribute__((noinline)) void miss(TNames* names, Tokens* t, const uint8_t* s, unsigned n, Batch* b, unsigned w)
{
    unsigned i = b->done + b->target[w];
    unsigned p = t->off[i];
    unsigned k = t->kind[i];
    unsigned size = (uint8_t)(b->end[w] - p);
    uint64_t v = 0;
    if (k >= T_CHAR)
    {
        size = literal(t, s, n, p, k, &v) - p;
    }
    else if (!size)
    {
        size = b->wide[b->used++].offset - p;
    }
    unsigned key = insert(names, t, s + p, p, size, k, v);
    t->id[i] = key;
    t->kind[i] = names->entry[key].kind;
}

static const uint8_t table[128];
static __attribute__((noinline)) void resolve(TNames* names, Tokens* t, const uint8_t* s, unsigned n, Batch* b, unsigned stop)
{
    uint8_t* kind = t->kind + b->done;
    uint32_t* id = t->id + b->done;
    const uint32_t* off = t->off + b->done;
    const __m256i_u* hot = names->keys;
    unsigned count = b->words;
    // Mark every word with an absolute end by zero low-byte length.
    b->used = 0;
    for (unsigned a = 0; a < b->across; ++a)
    {
        unsigned w = b->wide[a].ordinal;
        b->end[w] = (uint8_t)off[b->target[w]];
    }
    // The full table and the IDs of all hits are immutable during each
    // batch. Repair misses in order before probing the next one.
    enum
    {
        BLOCK = 128
    };
    for (unsigned base = 0; base < count; base += BLOCK)
    {
        unsigned length = count - base < BLOCK ? count - base : BLOCK;
        uint16_t repairs[BLOCK];
        unsigned failed = 0;
        for (unsigned j = 0; j < length; ++j)
        {
            unsigned w = base + j;
            unsigned i = b->target[w];
            unsigned p = off[i];
            unsigned size = (uint8_t)(b->end[w] - p);
            __m256i name = _mm256_maskz_loadu_epi8(_bzhi_u32(UINT32_MAX, size), s + p);
            unsigned slot = keyhash(name) & (T_HOT - 1);
            __m256i line = _mm256_loadu_si256(hot + slot);
            unsigned changed = _mm256_cmpneq_epi8_mask(line, name) & 0x7ffffff;
            unsigned fault = (changed != 0) | (size - 1 >= 27);
            uint64_t meta = _mm256_extract_epi64(line, 3);
            repairs[failed] = w;
            failed += fault;
            kind[i] = meta >> 24;
            id[i] = meta >> 32;
        }
        for (unsigned j = 0; j < failed; ++j)
        {
            unsigned w = repairs[j];
            unsigned i = b->target[w];
            kind[i] = table[s[off[i]]];
            miss(names, t, s, n, b, w);
        }
    }
    if (b->used != b->across)
    {
        abort();
    }
    b->done = stop;
    b->words = 0;
    b->across = 0;
    b->target[0] = 0;
}

static inline void add_targets(Batch* b, unsigned done, unsigned out, __m512i rank, uint64_t starts, uint64_t head)
{
    // One dense stream for an entire tile, in spelling order. The packed
    // target is an index in the token columns relative to the tile.
    uint64_t mask = _pext_u64(head, starts);
    __m512i list = _mm512_maskz_compress_epi8(mask, rank);
    __m512i add = _mm512_set1_epi16(out - done);
    uint16_t* dst = b->target + b->heads;
    _mm512_storeu_si512(dst, _mm512_add_epi16(add, _mm512_cvtepu8_epi16(_mm512_castsi512_si256(list))));
    unsigned count = __builtin_popcountll(mask);
    if (count > 32)
    {
        _mm512_storeu_si512(dst + 32, _mm512_add_epi16(add, _mm512_cvtepu8_epi16(_mm512_extracti64x4_epi64(list, 1))));
    }
    b->heads += count;
}

static const uint8_t table[128] = {['\t'] = T_BLANK,       [' '] = T_BLANK,        ['\r'] = T_BLANK, ['\n'] = T_LF,         ['\''] = T_CHAR, ['"'] = T_STRING,
                                   ['a' ... 'z'] = T_NAME, ['A' ... 'Z'] = T_NAME, ['_'] = T_NAME,   ['0' ... '9'] = T_NUM, ['('] = T_OPEN,  [')'] = T_CLOSE,
                                   ['['] = T_LEFT,         [']'] = T_RIGHT,        ['{'] = T_BEGIN,  ['}'] = T_END,         [','] = T_COMMA, [';'] = T_SEMI,
                                   [':'] = T_COLON,        ['.'] = T_DOT,          ['@'] = T_AT,     ['~'] = T_INV,         ['!'] = T_NOT,   ['<'] = T_LT,
                                   ['>'] = T_GT,           ['='] = T_ASSIGN,       ['+'] = T_ADD,    ['-'] = T_SUB,         ['*'] = T_MUL,   ['/'] = T_DIV,
                                   ['%'] = T_MOD,          ['&'] = T_BAND,         ['|'] = T_BOR,    ['^'] = T_XOR};
static inline uint64_t same(__m512i byte, uint8_t v)
{
    return _mm512_cmpeq_epi8_mask(byte, _mm512_set1_epi8(v));
}

static inline uint64_t through(uint64_t set, uint64_t reset, unsigned initial)
{
    // Carry into bit i of ~reset + set + initial. A set generates, a reset
    // kills, and all other bits propagate. The two event sets are disjoint.
    return (~reset + set + initial) ^ ~reset ^ set;
}

static inline uint64_t prefix(uint64_t x)
{
    x ^= x << 1;
    x ^= x << 2;
    x ^= x << 4;
    x ^= x << 8;
    x ^= x << 16;
    x ^= x << 32;
    return x;
}

static inline uint64_t below(unsigned n)
{
    return n >= 64 ? UINT64_MAX : _bzhi_u64(UINT64_MAX, n);
}

typedef struct Carry Carry;
struct Carry
{
    unsigned comment;
    unsigned string;
    unsigned semi;
    unsigned apostrophe;
    unsigned punct;
    unsigned word;
    unsigned literal;
    unsigned cold;
    unsigned exponent;
};

static __attribute__((noinline)) uint64_t quoted(Tokens* t, const uint8_t* s, unsigned n, unsigned p, Carry* c, __m512i k, uint64_t dslash, uint64_t* opening)
{
    uint64_t lf = same(k, T_LF);
    uint64_t space = lf | same(k, T_BLANK);
    uint8_t before = p ? s[p - 1] : ' ';
    unsigned blank = before == ' ' || before == '\n' || before == '\t' || before == '\r';
    uint64_t open = ((space << 1) | blank) & dslash;
    uint64_t comment = (through(open, lf, c->comment) | open) & ~lf;
    c->comment = comment >> 63;
    uint64_t quotes = same(k, T_STRING) & ~comment;
    uint64_t inside = prefix(quotes) ^ -(uint64_t)c->string;
    c->string = inside >> 63;
    uint64_t strings = quotes & inside;
    uint64_t mask = inside | quotes | comment;
    if (c->apostrophe > p)
    {
        mask |= below(c->apostrophe - p);
    }
    uint64_t a = same(k, T_CHAR) & ~mask;
    uint64_t chars = 0;
    while (a)
    {
        unsigned i = __builtin_ctzll(a);
        uint64_t v = 0;
        c->apostrophe = literal(t, s, n, p + i, T_CHAR, &v);
        chars |= 1ull << i;
        mask |= below(c->apostrophe - p) & ~below(i);
        a &= ~mask;
    }
    *opening = strings | chars;
    uint64_t bad = same(k, 0) & ~mask;
    if (bad)
    {
        problem(t, TX_BYTE, p + __builtin_ctzll(bad));
    }
    c->cold = c->string | c->comment | (c->apostrophe > p + 64);
    return mask | bad;
}

static bool decimal_prefix(const uint8_t* s, unsigned end)
{
    unsigned j = end;
    while (j && ((unsigned)(s[j - 1] - '0') <= 9 || s[j - 1] == '_' || (unsigned)((s[j - 1] | 32) - 'a') < 26))
    {
        --j;
    }
    bool based = j + 1 < end && s[j] == '0' && (s[j + 1] == 'x' || s[j + 1] == 'b' || s[j + 1] == 'o');
    return j < end && (unsigned)(s[j] - '0') <= 9 && !based;
}

// Decimal points and signed exponents are sparse. Do not join x1.5,
// xE+3, the range 0..4, or the end of 0x1e followed by an addition.
static __attribute__((noinline)) uint64_t glue(const uint8_t* s, unsigned p, uint64_t signs, uint64_t dots)
{
    uint64_t joins = 0;
    while (dots)
    {
        unsigned i = __builtin_ctzll(dots);
        if (p + i && (unsigned)(s[p + i - 1] - '0') <= 9 && decimal_prefix(s, p + i))
        {
            joins |= 1ull << i;
        }
        dots &= dots - 1;
    }
    while (signs)
    {
        unsigned i = __builtin_ctzll(signs);
        if (decimal_prefix(s, p + i - 1))
        {
            joins |= 1ull << i;
        }
        signs &= signs - 1;
    }
    return joins;
}

static inline void positions(uint32_t* out, __m512i v, unsigned base, unsigned count)
{
    __m512i add = _mm512_set1_epi32(base);
    _mm512_storeu_si512(out, _mm512_add_epi32(add, _mm512_cvtepu8_epi32(_mm512_castsi512_si128(v))));
    _mm512_storeu_si512(out + 16, _mm512_add_epi32(add, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(v, 1))));
    if (count > 32)
    {
        _mm512_storeu_si512(out + 32, _mm512_add_epi32(add, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(v, 2))));
        _mm512_storeu_si512(out + 48, _mm512_add_epi32(add, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(v, 3))));
    }
}

static const uint8_t index64[64] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
                                    22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43,
                                    44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63};

// Resolve the longest punctuation from its first byte, even when it
// straddles the boundary. Overlapping matches (e.g. ====) are uncommon.
static inline __m512i operators(__m512i k, __m512i next, uint8_t second, Carry* c, uint64_t* starts)
{
    uint64_t eq = same(next, '=');
    uint64_t binary = eq & _mm512_cmple_epu8_mask(_mm512_sub_epi8(k, _mm512_set1_epi8(T_NOT)), _mm512_set1_epi8(T_XOR - T_NOT));
    uint64_t left = same(k, T_LT) & same(next, '<');
    uint64_t right = same(k, T_GT) & same(next, '>');
    uint64_t dots = same(k, T_DOT) & same(next, '.');
    uint64_t arrow = same(k, T_ASSIGN) & same(next, '>');
    uint64_t assign = (left | right) & ((eq >> 1) | ((uint64_t)(second == '=') << 63));
    uint64_t pairs = binary | left | right | dots | arrow;
    uint64_t skip = c->punct | (pairs << 1) | (assign << 2);
    while (pairs & skip)
    {
        pairs ^= _blsi_u64(pairs & skip);
        assign &= pairs;
        skip = c->punct | (pairs << 1) | (assign << 2);
    }
    c->punct = (pairs >> 63) | (assign >> 62);
    *starts &= ~skip;
    k = _mm512_mask_set1_epi8(k, left, T_SHL);
    k = _mm512_mask_set1_epi8(k, right, T_SHR);
    k = _mm512_mask_set1_epi8(k, dots, T_RANGE);
    k = _mm512_mask_set1_epi8(k, arrow, T_ARROW);
    k = _mm512_mask_add_epi8(k, binary | assign, k, _mm512_set1_epi8(T_NE - T_NOT));
    return k;
}

static void long_end(Batch* b, unsigned offset)
{
    b->wide[b->across].ordinal = b->words;
    b->wide[b->across++].offset = offset;
    b->long_word = false;
}

bool t_scan(TNames* names, Tokens* t, const uint8_t* s, unsigned n)
{
    bool ok = t_prepare(t, n);
    if (ok)
    {
        Batch batch;
        batch.long_word = false;
        batch.heads = batch.done = batch.words = batch.across = 0;
        Carry c = {0};
        __m512i lo = _mm512_loadu_si512(table), hi = _mm512_loadu_si512(table + 64);
        __m512i order = _mm512_loadu_si512(index64);
        unsigned out = 0;
        for (unsigned p = 0; p < n; p += 64)
        {
            unsigned left = n - p;
            uint64_t live = below(left);
            __m512i raw = _mm512_mask_loadu_epi8(_mm512_set1_epi8(' '), live, s + p);
            __m512i next = _mm512_maskz_loadu_epi8(below(left - 1), s + p + 1);
            __m512i k = _mm512_permutex2var_epi8(lo, raw, hi);
            k = _mm512_maskz_mov_epi8(~_mm512_movepi8_mask(raw), k);
            uint64_t lf = same(k, T_LF);
            uint64_t space = _mm512_cmpge_epu8_mask(k, _mm512_set1_epi8(T_LF));
            uint64_t slash = same(k, T_DIV) & same(next, '/');
            uint64_t special = same(k, T_CHAR) | same(k, T_STRING) | same(k, 0) | slash;
            uint64_t skip = 0, literal_start = 0;
            if (__builtin_expect(special || c.cold, 0))
            {
                skip = quoted(t, s, n, p, &c, k, slash, &literal_start);
            }
            uint64_t semi = same(k, T_SEMI) & ~skip;
            uint64_t past = through(semi, lf, c.semi);
            if (semi & past)
            {
                problem(t, TX_SEMI, p + __builtin_ctzll(semi & past));
            }
            c.semi = ((past | semi) & ~lf) >> 63;
            uint64_t digit = same(k, T_NUM);
            uint64_t dots = same(k, T_DOT) & _mm512_cmple_epu8_mask(_mm512_sub_epi8(next, _mm512_set1_epi8('0')), _mm512_set1_epi8(9));
            uint64_t exponent = same(_mm512_or_si512(raw, _mm512_set1_epi8(32)), 'e');
            uint64_t signs = (same(k, T_ADD) | same(k, T_SUB)) & ((exponent << 1) | c.exponent);
            c.exponent = exponent >> 63;
            uint64_t word = (digit | same(k, T_NAME)) & ~skip;
            if (dots | signs)
            {
                uint64_t prev = ((word << 1) | c.word) & ~skip;
                word |= glue(s, p, signs & prev, dots & prev);
            }
            uint64_t old = (word << 1) | c.word;
            uint64_t end = (old & ~word) | (literal_start << 1) | c.literal;
            uint64_t starts = ~(space | skip | (word & old)) | literal_start;
            c.word = word >> 63;
            c.literal = literal_start >> 63;
            k = operators(k, next, left > 65 ? s[p + 65] : 0, &c, &starts);
            unsigned count = __builtin_popcountll(starts);
            __m512i dense = _mm512_maskz_compress_epi8(starts, k);
            __m512i offset = _mm512_maskz_compress_epi8(starts, order);
            _mm512_storeu_si512(t->kind + out, dense);
            positions(t->off + out, offset, p, count);
            add_targets(&batch, batch.done, out, order, starts, (word & ~old) | literal_start);
            out += count;
            if (word == UINT64_MAX)
            {
                batch.long_word = true;
            }
            else if (batch.long_word)
            {
                long_end(&batch, p + __builtin_ctzll(~word));
            }
            __m512i after = _mm512_add_epi8(order, _mm512_set1_epi8((char)p));
            _mm512_storeu_si512(batch.end + batch.words, _mm512_maskz_compress_epi8(end, after));
            batch.words += __builtin_popcountll(end);
            if (((p + 64) & (TILE - 1)) == 0)
            {
                unsigned pending = c.word | c.literal;
                if (batch.words + pending != batch.heads)
                {
                    abort();
                }
                resolve(names, t, s, n, &batch, out - pending);
                batch.heads = pending;
            }
        }
        if (c.word | c.literal)
        {
            if (batch.long_word)
            {
                long_end(&batch, n);
            }
            batch.end[batch.words++] = (uint8_t)n;
        }
        if (batch.heads != batch.words)
        {
            abort();
        }
        resolve(names, t, s, n, &batch, out);
        while (out && t->off[out - 1] >= t->fault)
        {
            --out;
        }
        t->count = out;
        t->kind[out] = T_EOF;
        t->off[out] = n;
        ok = !t->error;
    }
    return ok;
}
