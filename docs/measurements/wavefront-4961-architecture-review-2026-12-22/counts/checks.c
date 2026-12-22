// Counts behind the 22 December 2026 review of buster#5822 (#4961). No timing: what the dispatch skeleton's fused arm is given for
// free, and what a lowerer would have to do for it.
//   checks kinds  TRACE MERGES N   does a symbol's identity need the grammar state of every token, or only that of its first?
//   checks finder TRACE MERGES N   a vector finder of the longest symbol at every position, against a scalar search
//   checks frames TRACE            how predictable is the bracket frame a ')' closes, without the return-address stack?
//   checks stubs  TRACE MERGES N   the text the symbols' stubs take
// TRACE: buster-wf --record. MERGES: the body-mispredict record's skeleton/symbols files; N: how many of their merges to use.
// The streams, classes, states and merges are the skeleton's own: its source is included with main renamed.
#define main skeleton_main
#include "skel.c"
#undef main

#define MAX_LENGTH 12u
#define FIRST_SYMBOL 160u

static uint8_t flat[MAX_SYM][256];
static uint32_t length_of[MAX_SYM];

static void load(const char* path)
{
    const Rec r = rec_load(path);
    const size_t cap = (size_t)r.h->n_toks + 4096u;
    C = calloc(cap, 1u);
    X = calloc(cap, 1u);
    RED = calloc(cap, 1u);
    SEM = calloc(cap, 1u);
    CTL = calloc(cap, 1u);
    FB = calloc(cap, 1u);
    D = calloc(cap, 4u);
    n = stream_make(&r, 0, 0u, C, X, RED, SEM, CTL, FB, D);
    X[n] = 160u;
}

static void symbols(const char* merges, uint32_t count)
{
    setenv("MERGES", merges, 1);
    fuse(X, n, FB, count, FB, MAX_LENGTH);
    for (uint32_t s = FIRST_SYMBOL; s < n_sym; s += 1u)
    {
        length_of[s] = sym_flat(s, flat[s]);
    }
}

// At each dispatch, the longest learned string whose first state is right and whose kinds match, against the one whose states all match.
static void kinds(void)
{
    uint64_t found = 0u, wrong = 0u, dispatches = 0u;
    for (uint32_t t = 0u; t < n;)
    {
        uint32_t by_kind = 0u, by_state = 0u;
        for (uint32_t s = FIRST_SYMBOL; s < n_sym; s += 1u)
        {
            if (flat[s][0] == X[t] && t + length_of[s] <= n)
            {
                bool kind = true, state = true;
                for (uint32_t j = 1u; j < length_of[s] && kind; j += 1u)
                {
                    const bool inside = FB[t + j] == 0u;
                    kind = inside && flat[s][j] % 40u == C[t + j];
                    state = state && inside && flat[s][j] == X[t + j];
                }
                by_kind = kind && (by_kind == 0u || length_of[s] > length_of[by_kind]) ? s : by_kind;
                by_state = kind && state && (by_state == 0u || length_of[s] > length_of[by_state]) ? s : by_state;
            }
        }
        dispatches += 1u;
        found += by_kind != 0u;
        wrong += by_kind != 0u && by_kind != by_state;
        t += by_state != 0u ? length_of[by_state] : 1u;
    }
    printf("%u body tokens; dispatches a token: %.3f in merge order (the skeleton's), %.3f by longest match\n", n, (double)yn / n, (double)dispatches / n);
    printf("symbols chosen by kinds alone: %llu, with a wrong state inside: %llu (%.2f%%)\n", (unsigned long long)found, (unsigned long long)wrong, 100.0 * (double)wrong / (double)found);
}

typedef struct Level
{
    uint8_t base[128]; // node at this depth: where its row starts
    uint8_t next[128]; // row start + class of the next token: the node one token deeper
    uint8_t owner[128]; // the same slot: the node whose row it is
    uint8_t symbol[128]; // node one token deeper: the symbol that ends there, or 0
} Level;

static uint8_t root[64] __attribute__((aligned(64)));
static Level level[MAX_LENGTH] __attribute__((aligned(64)));

// out[t]: the longest learned symbol that starts at token t. cls: token classes, readable 64 bytes past the end.
static inline __attribute__((always_inline)) void find_symbols(const uint8_t* restrict cls, uint8_t* restrict out, uint32_t count, uint32_t depths)
{
    const __m512i first = _mm512_load_si512(root);
    for (uint32_t t = 0u; t < count; t += 64u)
    {
        __m512i node = _mm512_permutexvar_epi8(_mm512_loadu_si512(cls + t), first);
        __m512i best = _mm512_setzero_si512();
#pragma clang loop unroll(full)
        for (uint32_t d = 0u; d < depths; d += 1u)
        {
            const Level* const l = &level[d];
            const __m512i row = _mm512_permutex2var_epi8(_mm512_load_si512(l->base), node, _mm512_load_si512(l->base + 64));
            const __m512i slot = _mm512_add_epi8(row, _mm512_loadu_si512(cls + t + d + 1u));
            const __m512i owner = _mm512_permutex2var_epi8(_mm512_load_si512(l->owner), slot, _mm512_load_si512(l->owner + 64));
            const __mmask64 ok = _mm512_mask_cmpeq_epi8_mask(_mm512_test_epi8_mask(node, node), owner, node);
            node = _mm512_maskz_permutex2var_epi8(ok, _mm512_load_si512(l->next), slot, _mm512_load_si512(l->next + 64));
            const __m512i symbol = _mm512_permutex2var_epi8(_mm512_load_si512(l->symbol), node, _mm512_load_si512(l->symbol + 64));
            best = _mm512_mask_mov_epi8(best, _mm512_test_epi8_mask(symbol, symbol), symbol);
        }
        _mm512_storeu_si512(out + t, best);
    }
}
__attribute__((noinline)) void find_symbols_8(const uint8_t* cls, uint8_t* out, uint32_t count) { find_symbols(cls, out, count, 8u); }
__attribute__((noinline)) void find_symbols_11(const uint8_t* cls, uint8_t* out, uint32_t count) { find_symbols(cls, out, count, 11u); }

// The class strings (states dropped, duplicates merged) as a trie, one level a table. Returns the depths used, or 0 if a table is too small.
static uint8_t string_of[MAX_SYM][16];
static uint32_t string_length[MAX_SYM];
static uint32_t strings;
static uint32_t trie(void)
{
    static uint8_t path[MAX_LENGTH + 2u][256][16];
    static uint8_t ends[MAX_LENGTH + 2u][256];
    uint32_t nodes[MAX_LENGTH + 2u] = {0};
    uint32_t longest = 0u;
    bool fits = true;
    for (uint32_t s = FIRST_SYMBOL; s < n_sym; s += 1u)
    {
        uint8_t c[16] = {0};
        for (uint32_t j = 0u; j < length_of[s]; j += 1u) { c[j] = flat[s][j] % 40u; }
        uint32_t q = 0u;
        while (q < strings && (string_length[q] != length_of[s] || memcmp(string_of[q], c, 16u) != 0)) { q += 1u; }
        if (q == strings)
        {
            memcpy(string_of[q], c, 16u);
            string_length[q] = length_of[s];
            strings += 1u;
        }
    }
    for (uint32_t i = 0u; i < strings && fits; i += 1u)
    {
        longest = string_length[i] > longest ? string_length[i] : longest;
        for (uint32_t d = 1u; d <= string_length[i] && fits; d += 1u)
        {
            uint32_t j = 1u;
            while (j <= nodes[d] && memcmp(path[d][j], string_of[i], d) != 0) { j += 1u; }
            if (j > nodes[d])
            {
                nodes[d] = j;
                fits = j < 128u;
                memcpy(path[d][j], string_of[i], d);
            }
            if (d == string_length[i]) { ends[d][j] = (uint8_t)(i + 1u); }
        }
    }
    for (uint32_t j = 1u; j <= nodes[1]; j += 1u) { root[path[1][j][0]] = (uint8_t)j; }
    for (uint32_t d = 1u; d < longest && fits; d += 1u)
    {
        Level* const l = &level[d - 1u];
        bool used[256] = {false};
        for (uint32_t j = 1u; j <= nodes[d] && fits; j += 1u)
        {
            uint8_t child[64], kid[64];
            uint32_t kids = 0u;
            for (uint32_t c = 1u; c <= nodes[d + 1u]; c += 1u)
            {
                if (memcmp(path[d + 1u][c], path[d][j], d) == 0)
                {
                    child[kids] = (uint8_t)c;
                    kid[kids] = path[d + 1u][c][d];
                    kids += 1u;
                }
            }
            uint32_t b = 0u;
            bool clash = true;
            while (clash && b < 128u)
            {
                clash = false;
                for (uint32_t q = 0u; q < kids; q += 1u) { clash |= b + kid[q] >= 128u || used[b + kid[q]]; }
                b += clash;
            }
            fits = !clash;
            l->base[j] = (uint8_t)b;
            for (uint32_t q = 0u; q < kids && fits; q += 1u)
            {
                const uint32_t slot = b + kid[q];
                used[slot] = true;
                l->next[slot] = child[q];
                l->owner[slot] = (uint8_t)j;
            }
        }
        memcpy(l->symbol, ends[d + 1u], 128u);
    }
    printf("%u class strings, longest %u, nodes by depth:", strings, longest);
    for (uint32_t d = 1u; d <= longest; d += 1u) { printf(" %u", nodes[d]); }
    printf("%s\n", fits ? "" : " (a table is too small)");
    return fits ? longest - 1u : 0u;
}

static void finder(void)
{
    memset(C + n, 63, 128u);
    const uint32_t depths = trie();
    uint8_t* const out = aligned_alloc(64u, (size_t)(n + 191u) & ~(size_t)63u);
    if (depths != 0u && depths <= 11u)
    {
        (depths <= 8u ? find_symbols_8 : find_symbols_11)(C, out, n);
        uint64_t starts = 0u, differ = 0u;
        for (uint32_t t = 0u; t < n; t += 1u)
        {
            uint32_t best = 0u;
            for (uint32_t s = 0u; s < strings; s += 1u)
            {
                best = (best == 0u || string_length[s] > string_length[best - 1u]) && memcmp(C + t, string_of[s], string_length[s]) == 0 ? s + 1u : best;
            }
            starts += best != 0u;
            differ += best != out[t];
        }
        printf("find_symbols_%u: %u positions, %llu where a symbol starts, %llu differ from the scalar search\n", depths <= 8u ? 8u : 11u, n, (unsigned long long)starts, (unsigned long long)differ);
    }
}

// A one-pass predictor of the frame a ')' closes from the last K token classes: the longest context seen before predicts, all contexts learn.
typedef struct Entry { uint64_t key; uint8_t value, confidence; } Entry;
#define ENTRIES (UINT32_C(1) << 22)
static void frames(void)
{
    enum { GROUP, CALL, CONTROL, CAST, SIZE_OF, INDEX, FRAMES };
    static const char* const name[FRAMES] = {"group", "call", "control", "cast", "sizeof", "index"};
    static const uint32_t contexts[9] = {0u, 1u, 2u, 3u, 4u, 6u, 8u, 12u, 16u};
    static uint8_t stack[65536];
    uint8_t* const frame = calloc(n, 1u);
    uint32_t count[FRAMES] = {0u}, sp = 0u, closers = 0u;
    for (uint32_t t = 0u; t < n; t += 1u)
    {
        const uint8_t before = t != 0u ? C[t - 1u] : SEMI;
        sp = FB[t] != 0u ? 0u : sp;
        if (C[t] == LP)
        {
            const bool control = before == IF || before == WHILE || before == FOR || before == SWITCH;
            stack[sp++ & 65535u] = control ? CONTROL : X[t] / 40u == S_OPR ? CALL : before == SIZEOF ? SIZE_OF : C[t + 1u] == TYPE ? CAST : GROUP;
        }
        else if (C[t] == LB) { stack[sp++ & 65535u] = INDEX; }
        else if (C[t] == RP || C[t] == RB)
        {
            frame[t] = sp != 0u ? stack[--sp & 65535u] : GROUP;
            count[frame[t]] += 1u;
            closers += C[t] == RP;
        }
    }
    printf("%u body tokens, %u ')'; frames closed:", n, closers);
    for (uint32_t f = 0u; f < FRAMES; f += 1u) { printf(" %s %u", name[f], count[f]); }
    printf("\n");
    Entry* const table = malloc(sizeof(Entry) * ENTRIES);
    static const uint32_t histories[5] = {0u, 2u, 4u, 8u, 16u};
    for (uint32_t h = 0u; h < 5u; h += 1u)
    {
        memset(table, 0, sizeof(Entry) * ENTRIES);
        uint32_t misses = 0u;
        for (uint32_t t = 0u; t < n; t += 1u)
        {
            if (C[t] == RP)
            {
                uint8_t guess = GROUP;
                uint64_t hash = UINT64_C(1469598103934665603);
                uint32_t slot[9], slots = 0u;
                for (uint32_t c = 0u, k = 0u; c < 9u && contexts[c] <= histories[h]; c += 1u)
                {
                    for (; k < contexts[c]; k += 1u) { hash = (hash ^ (t > k ? C[t - k - 1u] + 1u : 0u)) * UINT64_C(1099511628211); }
                    const uint64_t key = (hash ^ (contexts[c] * UINT64_C(0x9E3779B97F4A7C15))) | 1u;
                    uint32_t at = (uint32_t)(key >> 20) & (ENTRIES - 1u);
                    while (table[at].key != 0u && table[at].key != key) { at = (at + 1u) & (ENTRIES - 1u); }
                    guess = table[at].key != 0u ? table[at].value : guess;
                    table[at].key = key;
                    slot[slots++] = at;
                }
                misses += guess != frame[t];
                for (uint32_t s = 0u; s < slots; s += 1u)
                {
                    Entry* const e = &table[slot[s]];
                    if (e->value == frame[t]) { e->confidence += e->confidence < 3u; }
                    else if (e->confidence != 0u) { e->confidence -= 1u; }
                    else { e->value = frame[t]; }
                }
            }
        }
        printf("  last %2u classes known: %u misses, %.4f a body token\n", histories[h], misses, (double)misses / n);
    }
}

static void stubs(void)
{
    static uint32_t uses[MAX_SYM + 1u];
    for (uint32_t i = 0u; i < yn; i += 1u) { uses[Y[i]] += 1u; }
    uint32_t used = 0u, bytes = 0u;
    for (uint32_t s = 0u; s < n_sym; s += 1u)
    {
        uint8_t f[256];
        if (uses[s] >= yn / 2000u + 1u)
        {
            used += 1u;
            bytes += (5u * sym_flat(s, f) + 11u + 15u) & ~15u; // a call a token, then the 11-byte jump to the next stub, 16-byte aligned
        }
    }
    printf("%u stubs used at least once in 2,000 dispatches, %u bytes\n", used, bytes);
}

int main(int argc, char** argv)
{
    const char* const mode = argc > 2 ? argv[1] : "";
    int status = 0;
    if (strcmp(mode, "frames") == 0)
    {
        load(argv[2]);
        frames();
    }
    else if (argc > 4)
    {
        load(argv[2]);
        symbols(argv[3], (uint32_t)atoi(argv[4]));
        if (strcmp(mode, "kinds") == 0) { kinds(); }
        else if (strcmp(mode, "finder") == 0) { finder(); }
        else if (strcmp(mode, "stubs") == 0) { stubs(); }
        else { status = 2; }
    }
    else { status = 2; }
    if (status != 0) { fprintf(stderr, "usage: checks kinds|finder|stubs TRACE MERGES N | checks frames TRACE\n"); }
    return status;
}
