// buster#6135, X0.1. Included by the patched engine's c_wavefront_base.h (counters) and, with BUSTER_WF_X0_TAPE defined,
// by c_wavefront.c in front of wf_compile_memory (the unit's tape and the token dump). Throwaway measuring code.
#ifndef BUSTER_WF_X0_COUNTERS
#define BUSTER_WF_X0_COUNTERS
#include <linux/perf_event.h>
#include <x86intrin.h>

// Stages: the engine's own (WF_STG_*). The tape takes FILE_SCOPE's place, which nothing else uses here.
#define WF_X0_STAGES 9u
#define WF_X0_TAPE_STAGE 5u
#define WF_X0_MAX_EVENTS 5u

static struct
{
    struct perf_event_mmap_page* page[WF_X0_MAX_EVENTS];
    int fd[WF_X0_MAX_EVENTS];
    uint32_t events;
    uint32_t stage;
    uint64_t last[WF_X0_MAX_EVENTS];
    uint64_t sum[WF_X0_STAGES][WF_X0_MAX_EVENTS];
    uint64_t switches;
    bool on;
} wf_x0;

static inline uint64_t wf_x0_read(uint32_t e)
{
    // The counter's value: only this thread runs on the pinned CPU and nothing is multiplexed, so the page's sequence
    // lock is left out. wf_x0_end checks both.
    const struct perf_event_mmap_page* const p = wf_x0.page[e];
    const uint32_t index = p->index;
    const uint64_t raw = (uint64_t)__rdpmc((int)(index - 1u));
    const uint32_t shift = 64u - p->pmc_width;
    return (uint64_t)p->offset + (uint64_t)(((int64_t)(raw << shift)) >> shift);
}

static __attribute__((noinline)) void wf_x0_switch(uint32_t stage)
{
    if (wf_x0.on)
    {
        uint64_t* const sum = wf_x0.sum[wf_x0.stage];
        for (uint32_t e = 0u; e < wf_x0.events; e += 1u)
        {
            const uint64_t now = wf_x0_read(e);
            sum[e] += now - wf_x0.last[e];
            wf_x0.last[e] = now;
        }
        wf_x0.switches += 1u;
    }
    wf_x0.stage = stage;
}
#endif

#if defined(BUSTER_WF_X0_TAPE) && !defined(BUSTER_WF_X0_TAPE_DONE)
#define BUSTER_WF_X0_TAPE_DONE
#define WF_X0_TAPE_CAP (UINT32_C(1) << 23)

static uint8_t* wf_x0_kind;
static uint32_t* wf_x0_data;
static uint32_t wf_x0_count;
static uint32_t wf_x0_open[1u << 16];
static uint32_t wf_x0_open_count;
static uint32_t wf_x0_unmatched;

// X0_EVENTS: up to three raw events in hexadecimal, separated by commas, beside user cycles and instructions.
static void wf_x0_begin(void)
{
    wf_libc_need();
    uint8_t* const mem = (uint8_t*)mmap(NULL, (size_t)WF_X0_TAPE_CAP * 5u, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    wf_x0_kind = mem;
    wf_x0_data = (uint32_t*)(void*)(mem + WF_X0_TAPE_CAP);
    uint64_t config[WF_X0_MAX_EVENTS] = { PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS };
    uint32_t n = 2u;
    const char* s = getenv("X0_EVENTS");
    while (s != NULL && *s != '\0' && n < WF_X0_MAX_EVENTS)
    {
        char* end = NULL;
        config[n++] = strtoull(s, &end, 16);
        s = *end == ',' ? end + 1 : NULL;
    }
    bool ok = getenv("X0_COUNT") != NULL;
    int leader = -1;
    for (uint32_t e = 0u; ok && e < n; e += 1u)
    {
        struct perf_event_attr a;
        memset(&a, 0, sizeof(a));
        a.size = sizeof(a);
        a.type = e < 2u ? PERF_TYPE_HARDWARE : PERF_TYPE_RAW;
        a.config = config[e];
        a.exclude_kernel = 1;
        a.exclude_hv = 1;
        a.pinned = e == 0u;
        a.disabled = e == 0u;
        a.read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;
        wf_x0.fd[e] = (int)syscall(SYS_perf_event_open, &a, 0, -1, leader, 0);
        ok = wf_x0.fd[e] >= 0;
        leader = e == 0u ? wf_x0.fd[0] : leader;
        void* const p = ok ? mmap(NULL, 4096u, PROT_READ, MAP_SHARED, wf_x0.fd[e], 0) : MAP_FAILED;
        ok = ok && p != MAP_FAILED;
        wf_x0.page[e] = (struct perf_event_mmap_page*)p;
    }
    wf_x0.events = ok ? n : 0u;
    if (ok)
    {
        (void)syscall(SYS_ioctl, wf_x0.fd[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP);
        for (uint32_t e = 0u; e < n; e += 1u)
        {
            ok = ok && wf_x0.page[e]->cap_user_rdpmc && wf_x0.page[e]->index != 0u;
            wf_x0.last[e] = ok ? wf_x0_read(e) : 0u;
        }
        if (!ok)
        {
            fprintf(stderr, "x0: the counters can't be read from user mode\n");
            wf_x0.events = 0u;
        }
    }
    wf_x0.on = wf_x0.events != 0u;
}

// Appends the engine's tile to the unit's tape and links brackets: an opener's and a closer's data become the other's
// place. A punctuator's data is its source offset otherwise, and a name's its identifier.
static uint32_t wf_x0_take_tile(WfEngine* eng, uint32_t n)
{
    const uint32_t before = wf_x0.stage;
    wf_x0_switch(WF_X0_TAPE_STAGE);
    const WfTile* const tile = eng->tile;
    uint32_t at = wf_x0_count;
    if (at + n + 64u > WF_X0_TAPE_CAP)
    {
        wf_fail_cold(eng, "x0: the tape is full");
    }
    else
    {
        const __m512i lo = _mm512_set1_epi8(WF_TOK_LPAREN);
        const __m512i six = _mm512_set1_epi8(5);
        for (uint32_t i = 0u; i < n; i += 64u)
        {
            const uint32_t left = n - i;
            const uint64_t live = left >= 64u ? ~UINT64_C(0) : (UINT64_C(1) << left) - 1u;
            const __m512i k = _mm512_maskz_loadu_epi8(live, tile->kind + i);
            _mm512_mask_storeu_epi8(wf_x0_kind + at + i, live, k);
            for (uint32_t q = 0u; q < 64u; q += 16u)
            {
                const __mmask16 m = (__mmask16)(live >> q);
                _mm512_mask_storeu_epi32(wf_x0_data + at + i + q, m, _mm512_maskz_loadu_epi32(m, tile->data + i + q));
            }
            // ( ) { } [ ] are kinds 16 to 21, the closers odd.
            uint64_t brackets = _mm512_mask_cmple_epu8_mask(live, _mm512_sub_epi8(k, lo), six);
            const uint64_t closers = _mm512_test_epi8_mask(k, _mm512_set1_epi8(1));
            while (brackets != 0u)
            {
                const uint32_t b = (uint32_t)_tzcnt_u64(brackets);
                const uint32_t me = at + i + b;
                brackets &= brackets - 1u;
                if (((closers >> b) & 1u) != 0u)
                {
                    const uint32_t open = wf_x0_open_count != 0u ? wf_x0_open[wf_x0_open_count - 1u] : UINT32_MAX;
                    if (open != UINT32_MAX && wf_x0_kind[open] + 1u == wf_x0_kind[me])
                    {
                        wf_x0_open_count -= 1u;
                        wf_x0_data[open] = me;
                        wf_x0_data[me] = open;
                    }
                    else
                    {
                        wf_x0_unmatched += 1u;
                    }
                }
                else
                {
                    wf_x0_open[wf_x0_open_count] = me;
                    wf_x0_open_count += wf_x0_open_count < 65535u;
                }
            }
        }
        wf_x0_count = at + n;
    }
    wf_x0_switch(before);
    return n;
}

// One line a token for compare.py: a letter for the class of token and its text or value.
static void wf_x0_dump(WfEngine* eng, const char* path)
{
    FILE* const f = fopen(path, "w");
    static uint8_t buf[1u << 20];
    for (uint32_t i = 0u; f != NULL && i < wf_x0_count; i += 1u)
    {
        const uint8_t k = wf_x0_kind[i];
        const uint32_t d = wf_x0_data[i];
        const uint8_t* const src = eng->src;
        if (k == WF_TOK_STR)
        {
            uint64_t p = d;
            uint64_t e = d + 1u;
            uint64_t s = p;
            while (s > 0u && (src[s - 1u] == 'L' || src[s - 1u] == 'u' || src[s - 1u] == 'U' || src[s - 1u] == '8' || src[s - 1u] == 'R'))
            {
                s -= 1u;
            }
            s = s > 0u && (wf_ident_char_lut[src[s - 1u]] != 0u) ? p : s;
            if (p > s && src[p - 1u] == 'R')
            {
                uint64_t q = p + 1u;
                while (src[q] != '(')
                {
                    q += 1u;
                }
                const uint64_t dn = q - (p + 1u);
                e = q + 1u;
                while (!(src[e] == ')' && memcmp(src + e + 1u, src + p + 1u, dn) == 0 && src[e + 1u + dn] == '"'))
                {
                    e += 1u;
                }
                e += dn + 2u;
            }
            else
            {
                while (src[e] != '"')
                {
                    e += src[e] == '\\' ? 2u : 1u;
                }
                e += 1u;
            }
            fprintf(f, "s ");
            for (uint64_t c = s; c < e; c += 1u)
            {
                // A spliced line is one line to the comparison.
                if (src[c] == '\\' && src[c + 1u] == '\n')
                {
                    c += 1u;
                }
                else
                {
                    fputc(src[c], f);
                }
            }
            fputc('\n', f);
        }
        else if (k == WF_TOK_INT)
        {
            fprintf(f, "i %u\n", d);
        }
        else if (k == WF_TOK_INT64)
        {
            fprintf(f, "i %llu\n", (unsigned long long)eng->i64_pool[d]);
        }
        else if (k == WF_TOK_FLOAT)
        {
            const uint8_t fk = eng->f64_kind[d];
            if (fk == WF_FLOAT_LIT_FLOAT)
            {
                float v;
                const uint32_t bits = (uint32_t)eng->f64_pool[d];
                memcpy(&v, &bits, 4u);
                fprintf(f, "f %a\n", (double)v);
            }
            else if (fk == WF_FLOAT_LIT_LONG_DOUBLE)
            {
                fprintf(f, "l %La\n", wf_f64_literal_ldouble(eng, d));
            }
            else
            {
                double v;
                memcpy(&v, &eng->f64_pool[d], 8u);
                fprintf(f, "d %a\n", v);
            }
        }
        else if (k == WF_TOK_CHAR)
        {
            fprintf(f, "c %d\n", (int)d);
        }
        else if (k >= WF_TOK_LPAREN && k <= WF_TOK_INC)
        {
            const WfPpTok t = { .kind = k, .len = 1u, .data = 0u };
            const uint32_t n = wf_pp_spell_tok_cold(eng, &t, buf, (uint32_t)sizeof(buf) - 1u);
            fprintf(f, "p %.*s\n", (int)n, buf);
        }
        else if (k == WF_TOK_PRAGMA_PACK)
        {
            fprintf(f, "# pragma\n");
        }
        else
        {
            const WfPpTok t = { .kind = k, .len = 1u, .data = d };
            const uint32_t n = wf_pp_spell_tok_cold(eng, &t, buf, (uint32_t)sizeof(buf) - 1u);
            fprintf(f, "%c %.*s\n", k == WF_TOK_IDENT || k == WF_TOK_MACRO_IDENT || (k >= WF_TOK_KW_FIRST && k <= WF_TOK_KW_LAST) ? 'n' : k == WF_TOK_PP_NUMBER ? 'q' : '?', (int)n, buf);
        }
    }
    if (f != NULL)
    {
        fclose(f);
    }
}

#include "../templates/cxx_tape.h"

typedef struct WfX0Names WfX0Names;
struct WfX0Names
{
    char* text;
    uint32_t* at;
    uint32_t* slot;
    uint32_t count;
    uint32_t bytes;
};

static uint32_t wf_x0_name(WfX0Names* names, const char* s, uint32_t len)
{
    uint32_t h = 2166136261u;
    for (uint32_t i = 0u; i < len; i += 1u)
    {
        h = (h ^ (uint8_t)s[i]) * 16777619u;
    }
    uint32_t at = h & 0xfffffu;
    while (names->slot[at] != 0u && !(names->at[names->slot[at]] - names->at[names->slot[at] - 1u] == len && memcmp(names->text + names->at[names->slot[at] - 1u], s, len) == 0))
    {
        at = (at + 1u) & 0xfffffu;
    }
    if (names->slot[at] == 0u)
    {
        memcpy(names->text + names->bytes, s, len);
        names->bytes += len;
        names->count += 1u;
        names->at[names->count] = names->bytes;
        names->slot[at] = names->count;
    }
    return names->slot[at] - 1u;
}

// The unit as a C++ tape for templates/ (cxx_tape.h): C's pieces of ::, ..., ->*, .* and <=> are joined where they touch,
// a string's suffix joins it, and C++'s keywords get their kinds. Names keep one number each.
static void wf_x0_write_tape(WfEngine* eng, const char* path)
{
    static const struct { const char* text; uint8_t kind; } words[] = {
#define X(name, text) { text, K_##name },
        X0_KEYWORDS(X)
#undef X
#define X(text, kind) { text, kind },
        X0_ALIASES(X)
#undef X
    };
    static const struct { const char* text; uint8_t kind; } traits[] = {
#define X(name, kind) { #name, kind },
#include "../templates/traits.inc"
#undef X
    };
    static uint8_t buf[1u << 20];
    static uint8_t word_kind[1u << 20];
    WfX0Names names = { 0 };
    names.text = (char*)calloc(1u, 1u << 24);
    names.at = (uint32_t*)calloc(1u << 20, 4u);
    names.slot = (uint32_t*)calloc(1u << 20, 4u);
    uint8_t* const kind = (uint8_t*)calloc(wf_x0_count + 64u, 1u);
    uint32_t* const data = (uint32_t*)calloc(wf_x0_count + 64u, 4u);
    uint32_t* const place = (uint32_t*)calloc(wf_x0_count + 64u, 4u);
    for (uint32_t i = 0u; i < sizeof(words) / sizeof(words[0]); i += 1u)
    {
        if (words[i].text != NULL)
        {
            word_kind[wf_x0_name(&names, words[i].text, (uint32_t)strlen(words[i].text))] = words[i].kind;
        }
    }
    for (uint32_t i = 0u; i < sizeof(traits) / sizeof(traits[0]); i += 1u)
    {
        word_kind[wf_x0_name(&names, traits[i].text, (uint32_t)strlen(traits[i].text))] = traits[i].kind;
    }
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < wf_x0_count; i += 1u)
    {
        const uint8_t k = wf_x0_kind[i];
        const uint32_t d = wf_x0_data[i];
        // How many of the tokens from here touch: a punctuator's datum is its place in the source.
        const bool two = i + 1u < wf_x0_count && wf_x0_data[i + 1u] == d + 1u;
        const uint8_t k1 = i + 1u < wf_x0_count ? wf_x0_kind[i + 1u] : 0u;
        uint8_t to = k;
        uint32_t datum = 0u;
        uint32_t take = 1u;
        place[i] = n;
        if (k == WF_TOK_COLON && k1 == WF_TOK_COLON && two)
        {
            to = K_SCOPE;
            take = 2u;
        }
        else if (k == WF_TOK_DOT && k1 == WF_TOK_DOT)
        {
            to = K_ELLIPSIS;
            take = 3u;
        }
        else if (k == WF_TOK_DOT && k1 == WF_TOK_STAR && two)
        {
            to = K_DOTSTAR;
            take = 2u;
        }
        else if (k == WF_TOK_ARROW && k1 == WF_TOK_STAR && wf_x0_data[i + 1u] == d + 2u)
        {
            to = K_ARROWSTAR;
            take = 2u;
        }
        else if (k == WF_TOK_LE && k1 == WF_TOK_GT && wf_x0_data[i + 1u] == d + 2u)
        {
            to = K_SPACESHIP;
            take = 2u;
        }
        else if (k == WF_TOK_PRAGMA_PACK)
        {
            take = 0u;
        }
        else if (k >= WF_TOK_LPAREN && k <= WF_TOK_RBRACKET)
        {
            datum = d;
        }
        else if (k == WF_TOK_INT64)
        {
            to = K_LIT_INT;
            datum = 0x80000000u | ((uint32_t)eng->i64_pool[d] & 0x7fffffffu);
        }
        else if (k == WF_TOK_INT)
        {
            datum = d & 0x7fffffffu;
        }
        else if (k == WF_TOK_FLOAT)
        {
            datum = eng->f64_kind[d];
        }
        else if (k == WF_TOK_STR)
        {
            // A name behind a string is its suffix, unless the string is extern's.
            datum = k1 == WF_TOK_IDENT && !(i > 0u && n > 0u && kind[n - 1u] == K_EXTERN) ? 1u : 0u;
            take = datum + 1u;
        }
        else if (k == WF_TOK_CHAR || k == WF_TOK_PP_NUMBER)
        {
            to = k == WF_TOK_CHAR ? K_LIT_CHAR : K_LIT_INT;
        }
        else if (k >= WF_TOK_KW_FIRST || k == WF_TOK_IDENT)
        {
            const WfPpTok t = { .kind = k, .len = 1u, .data = d };
            const uint32_t len = wf_pp_spell_tok_cold(eng, &t, buf, (uint32_t)sizeof(buf) - 1u);
            datum = wf_x0_name(&names, (const char*)buf, len);
            to = word_kind[datum] != 0u ? word_kind[datum] : K_IDENT;
        }
        if (take != 0u)
        {
            kind[n] = to;
            data[n] = datum;
            n += 1u;
        }
        for (uint32_t j = 1u; j < take; j += 1u)
        {
            place[i + j] = n - 1u;
        }
        i += take != 0u ? take - 1u : 0u;
    }
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        data[i] = kind[i] >= K_LPAREN && kind[i] <= K_RBRACKET ? place[data[i]] : data[i];
    }
    FILE* const f = fopen(path, "w");
    if (f != NULL)
    {
        const X0TapeHeader h = { X0_TAPE_MAGIC, n, names.count, names.bytes };
        fwrite(&h, sizeof(h), 1u, f);
        fwrite(kind, 1u, (n + 3u) & ~3u, f);
        fwrite(data, 4u, n, f);
        fwrite(names.at, 4u, names.count + 1u, f);
        fwrite(names.text, 1u, names.bytes, f);
        fclose(f);
    }
}

// Prints one line a stage and ends the process.
static __attribute__((noreturn)) void wf_x0_end(WfEngine* eng)
{
    wf_x0_switch(0u);
    wf_x0.on = false;
    static const char* const names[WF_X0_STAGES] = { "other", "lex", "intern", "pp", "structure", "tape", "body", "encode", "elf" };
    int status = 0;
    if (eng->failed || wf_x0_open_count != 0u || wf_x0_unmatched != 0u)
    {
        fprintf(stderr, "x0: failed: %s (open brackets %u, unmatched %u)\n", eng->fail_reason != NULL ? eng->fail_reason : "brackets", wf_x0_open_count, wf_x0_unmatched);
        status = 1;
    }
    else
    {
        if (wf_x0.events != 0u)
        {
            uint64_t t[3] = { 0 };
            const long got = read(wf_x0.fd[0], t, sizeof(t));
            const double share = got == (long)sizeof(t) && t[1] != 0u ? 100.0 * (double)t[2] / (double)t[1] : 0.0;
            for (uint32_t s = 0u; s < 6u; s += 1u)
            {
                printf("%s", names[s]);
                for (uint32_t e = 0u; e < wf_x0.events; e += 1u)
                {
                    printf("\t%llu", (unsigned long long)wf_x0.sum[s][e]);
                }
                printf("\n");
            }
            printf("running\t%.2f\tswitches\t%llu\n", share, (unsigned long long)wf_x0.switches);
        }
        printf("tokens\t%u\tidents\t%u\tmacros\t%u\theaders\t%u\n", wf_x0_count, eng->ident_count, eng->macro_count, eng->hdr_cache_count);
        fflush(stdout);
        const char* const path = getenv("X0_TOKENS");
        if (path != NULL)
        {
            wf_x0_dump(eng, path);
        }
        if (getenv("X0_TAPE") != NULL)
        {
            wf_x0_write_tape(eng, getenv("X0_TAPE"));
        }
    }
    _exit(status);
}
#endif
