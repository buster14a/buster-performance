// opsim: models of the instruction supply over a compile's exact instruction stream (trace.sh's trace).
//
//   opsim TRACE.t32 INSTRUCTIONS.txt SYMBOLS.txt OUT-PREFIX
//
// TRACE.t32: a 64-bit count, then that many 32-bit instruction addresses in execution order.
// INSTRUCTIONS.txt: "address length" in hex, one line an instruction, for every function the trace enters.
// SYMBOLS.txt: nm -S -n's "address size type name" for the executable's functions.
//
// The op cache's model (Zen 5: 64 sets of 16 ways, an entry up to six instructions that start in one 64-byte line
// and ends at a taken branch): a lookup at the address after a taken branch and after an entry's end; a miss decodes
// the instructions and builds an entry. The instruction cache's model: 64 sets of 8 ways of 64-byte lines, read for
// the lines the decoders read. Both see the retired stream alone: the wrong path's fetches are not in a trace.
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct
{
    uint32_t addr[12];
    uint32_t count;
    uint32_t tag;
    uint64_t stamp;
} Entry;

typedef struct
{
    const char* name;
    uint32_t sets, ways, cap;
    int shift_extra; // sets index: (addr >> 6) & (sets - 1)
    Entry* entries;
    uint64_t clock;
    // running state
    Entry* current;   // entry being consumed (mode 1) or built (mode 2)
    Entry build;
    uint32_t index;
    int mode;         // 0 need a lookup, 1 consuming, 2 building
    uint64_t lookups, misses, from_cache, from_decoder, episodes;
    int was_decoding;
    // the instruction cache this model's decoders read
    uint64_t* ic_tags;
    uint64_t* ic_stamps;
    uint32_t ic_sets, ic_ways;
    uint64_t ic_reads, ic_misses;
    uint32_t ic_last_line;
    // per function
    uint64_t* f_lookups;
    uint64_t* f_misses;
    uint64_t* f_decoded;
    uint64_t* f_ic_misses;
} Model;

static uint32_t text_lo, text_hi;
static uint8_t* ilen;       // an instruction's length at its address, 0 where unknown
static uint32_t* fidx;      // an address's function index + 1
static uint32_t nfuncs;

static void model_init(Model* m, const char* name, uint32_t sets, uint32_t ways, uint32_t cap, uint32_t ic_sets, uint32_t ic_ways)
{
    memset(m, 0, sizeof(*m));
    m->name = name; m->sets = sets; m->ways = ways; m->cap = cap;
    m->entries = calloc((size_t)sets * ways, sizeof(Entry));
    m->ic_sets = ic_sets; m->ic_ways = ic_ways;
    m->ic_tags = calloc((size_t)ic_sets * ic_ways, 8);
    m->ic_stamps = calloc((size_t)ic_sets * ic_ways, 8);
    m->ic_last_line = 0xffffffffu;
    m->f_lookups = calloc(nfuncs + 1, 8); m->f_misses = calloc(nfuncs + 1, 8); m->f_decoded = calloc(nfuncs + 1, 8); m->f_ic_misses = calloc(nfuncs + 1, 8);
}

static Entry* model_find(Model* m, uint32_t a)
{
    Entry* set = m->entries + (size_t)((a >> 6) & (m->sets - 1)) * m->ways;
    Entry* found = NULL;
    for (uint32_t w = 0; w < m->ways; w += 1)
    {
        if (set[w].count != 0 && set[w].tag == a) { found = &set[w]; }
    }
    return found;
}

static void model_insert(Model* m, const Entry* e)
{
    Entry* set = m->entries + (size_t)((e->tag >> 6) & (m->sets - 1)) * m->ways;
    Entry* victim = &set[0];
    for (uint32_t w = 0; w < m->ways; w += 1)
    {
        if (set[w].count != 0 && set[w].tag == e->tag) { victim = &set[w]; break; }
        if (set[w].count == 0) { victim = &set[w]; break; }
        if (set[w].stamp < victim->stamp) { victim = &set[w]; }
    }
    *victim = *e;
    m->clock += 1;
    victim->stamp = m->clock;
}

static void model_ic_read(Model* m, uint32_t a, uint32_t f)
{
    const uint32_t line = a >> 6;
    if (line != m->ic_last_line)
    {
        m->ic_last_line = line;
        m->ic_reads += 1;
        uint64_t* tags = m->ic_tags + (size_t)(line & (m->ic_sets - 1)) * m->ic_ways;
        uint64_t* stamps = m->ic_stamps + (size_t)(line & (m->ic_sets - 1)) * m->ic_ways;
        uint32_t hit = m->ic_ways, victim = 0;
        for (uint32_t w = 0; w < m->ic_ways; w += 1)
        {
            if (tags[w] == (uint64_t)line + 1) { hit = w; }
            if (stamps[w] < stamps[victim]) { victim = w; }
        }
        m->clock += 1;
        if (hit == m->ic_ways)
        {
            m->ic_misses += 1;
            m->f_ic_misses[f] += 1;
            tags[victim] = (uint64_t)line + 1;
            stamps[victim] = m->clock;
        }
        else
        {
            stamps[hit] = m->clock;
        }
    }
}

// One instruction at address a (already remapped), in function f; taken says control leaves it for somewhere other
// than the next instruction.
static inline void model_step(Model* m, uint32_t a, uint32_t f, int taken)
{
    if (m->mode == 1)
    {
        if (m->index < m->current->count && m->current->addr[m->index] == a) { m->index += 1; m->from_cache += 1; }
        else { m->mode = 0; }
    }
    else if (m->mode == 2)
    {
        if (m->build.count < m->cap && (m->build.tag >> 6) == (a >> 6))
        {
            m->build.addr[m->build.count] = a; m->build.count += 1; m->from_decoder += 1; m->f_decoded[f] += 1;
            model_ic_read(m, a, f);
        }
        else { model_insert(m, &m->build); m->mode = 0; }
    }
    if (m->mode == 0)
    {
        m->lookups += 1; m->f_lookups[f] += 1;
        Entry* e = model_find(m, a);
        if (e != NULL)
        {
            m->clock += 1; e->stamp = m->clock;
            m->current = e; m->index = 1; m->mode = 1; m->from_cache += 1; m->was_decoding = 0;
        }
        else
        {
            m->misses += 1; m->f_misses[f] += 1;
            if (!m->was_decoding) { m->episodes += 1; m->was_decoding = 1; }
            m->build.tag = a; m->build.addr[0] = a; m->build.count = 1; m->mode = 2; m->from_decoder += 1; m->f_decoded[f] += 1;
            model_ic_read(m, a, f);
        }
    }
    if (taken)
    {
        if (m->mode == 2) { model_insert(m, &m->build); }
        m->mode = 0;
    }
}

typedef struct { uint32_t addr, size; char name[60]; } Function;

int main(int argc, char** argv)
{
    if (argc < 5) { fprintf(stderr, "usage: opsim TRACE INSTRUCTIONS SYMBOLS OUT-PREFIX\n"); return 2; }
    int fd = open(argv[1], O_RDONLY);
    struct stat st; fstat(fd, &st);
    const uint8_t* map = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    const uint64_t count = *(const uint64_t*)map;
    const uint32_t* trace = (const uint32_t*)(map + 8);
    if (8 + 4 * count > (uint64_t)st.st_size) { fprintf(stderr, "short trace\n"); return 1; }

    // symbols
    Function* funcs = malloc(sizeof(Function) * 400000);
    FILE* sf = fopen(argv[3], "r");
    char line[512];
    text_lo = 0xffffffffu; text_hi = 0;
    while (fgets(line, sizeof(line), sf))
    {
        unsigned long a, s; char t; char name[256];
        if (sscanf(line, "%lx %lx %c %255s", &a, &s, &t, name) == 4 && (t == 't' || t == 'T' || t == 'w' || t == 'W' || t == 'i'))
        {
            funcs[nfuncs].addr = (uint32_t)a; funcs[nfuncs].size = (uint32_t)s; snprintf(funcs[nfuncs].name, sizeof(funcs[nfuncs].name), "%s", name);
            nfuncs += 1;
            if (a < text_lo) text_lo = (uint32_t)a;
            if (a + s > text_hi) text_hi = (uint32_t)(a + s);
        }
    }
    fclose(sf);
    text_hi += 64;
    const uint32_t span = text_hi - text_lo;
    ilen = calloc(span, 1);
    fidx = calloc(span, 4);
    for (uint32_t i = 0; i < nfuncs; i += 1)
    {
        for (uint32_t b = 0; b < funcs[i].size; b += 1) { fidx[funcs[i].addr - text_lo + b] = i + 1; }
    }
    FILE* inf = fopen(argv[2], "r");
    while (fgets(line, sizeof(line), inf))
    {
        unsigned long a, l;
        if (sscanf(line, "%lx %lx", &a, &l) == 2 && a >= text_lo && a < text_hi) { ilen[a - text_lo] = (uint8_t)l; }
    }
    fclose(inf);

    // pass 1: counts, unknown lengths, the taken transfers
    uint32_t* exec = calloc(span, 4);
    uint64_t outside = 0, unknown = 0, taken_total = 0;
    for (uint64_t i = 0; i < count; i += 1)
    {
        const uint32_t a = trace[i];
        if (a < text_lo || a >= text_hi) { outside += 1; continue; }
        exec[a - text_lo] += 1;
        if (ilen[a - text_lo] == 0) { unknown += 1; }
    }
    uint64_t distinct = 0, distinct_bytes = 0;
    for (uint32_t b = 0; b < span; b += 1) { if (exec[b]) { distinct += 1; distinct_bytes += ilen[b]; } }
    fprintf(stderr, "trace: %llu instructions, %llu outside the text, %llu of unknown length; %llu distinct instructions in %llu bytes\n",
            (unsigned long long)count, (unsigned long long)outside, (unsigned long long)unknown, (unsigned long long)distinct, (unsigned long long)distinct_bytes);

    // layouts: 0 as built; 1 the executed instructions packed in address order (everything never run taken out);
    // 2 packed, the instructions run at least 1/100,000 of the stream's length first and the rest after them
    enum { LAYOUTS = 3 };
    uint32_t* remap[LAYOUTS];
    remap[0] = NULL;
    remap[1] = calloc(span, 4);
    remap[2] = calloc(span, 4);
    {
        uint32_t next = 0x1000;
        for (uint32_t b = 0; b < span; b += 1) { if (exec[b]) { remap[1][b] = next; next += ilen[b] ? ilen[b] : 4; } }
        const uint32_t threshold = (uint32_t)(count / 100000);
        next = 0x1000;
        for (uint32_t b = 0; b < span; b += 1) { if (exec[b] >= threshold) { remap[2][b] = next; next += ilen[b] ? ilen[b] : 4; } }
        fprintf(stderr, "layout 2: %u bytes run at least %u times each\n", next - 0x1000, threshold);
        next = (next + 4095) & ~4095u;
        for (uint32_t b = 0; b < span; b += 1) { if (exec[b] && exec[b] < threshold) { remap[2][b] = next; next += ilen[b] ? ilen[b] : 4; } }
    }

    enum { SHAPES = 7 };
    static const struct { const char* name; uint32_t sets, ways, cap, ic_sets, ic_ways; } shapes[SHAPES] = {
        { "64x16x6 (Zen 5), ic 32K", 64, 16, 6, 64, 8 },
        { "64x16x8", 64, 16, 8, 64, 8 },
        { "128x16x6 (twice)", 128, 16, 6, 128, 8 },
        { "256x16x6 (four times)", 256, 16, 6, 256, 8 },
        { "512x16x6 (eight times)", 512, 16, 6, 512, 8 },
        { "32x16x6 (half)", 32, 16, 6, 32, 8 },
        { "64x12x6", 64, 12, 6, 64, 8 },
    };
    static Model models[LAYOUTS][SHAPES];
    for (int l = 0; l < LAYOUTS; l += 1) { for (int s = 0; s < SHAPES; s += 1) { model_init(&models[l][s], shapes[s].name, shapes[s].sets, shapes[s].ways, shapes[s].cap, shapes[s].ic_sets, shapes[s].ic_ways); } }

    uint64_t* f_instr = calloc(nfuncs + 1, 8);
    uint64_t* f_taken = calloc(nfuncs + 1, 8);
    // pass 2
    uint32_t prev = 0;
    int have_prev = 0;
    for (uint64_t i = 0; i <= count; i += 1)
    {
        uint32_t a = 0;
        int inside = 0;
        if (i < count) { a = trace[i]; inside = a >= text_lo && a < text_hi; }
        if (have_prev)
        {
            const uint32_t p = prev - text_lo;
            const uint32_t length = ilen[p];
            int taken = 1;
            if (inside)
            {
                if (length != 0) { taken = a != prev + length; }
                else { taken = !(a > prev && a - prev <= 15); }
            }
            const uint32_t f = fidx[p];
            f_instr[f] += 1;
            f_taken[f] += (uint64_t)taken;
            taken_total += (uint64_t)taken;
            for (int l = 0; l < LAYOUTS; l += 1)
            {
                const uint32_t mapped = l == 0 ? prev : remap[l][p];
                for (int s = 0; s < SHAPES; s += 1) { model_step(&models[l][s], mapped, f, taken); }
            }
        }
        have_prev = inside;
        prev = a;
    }
    printf("instructions %llu taken transfers %llu distinct instructions %llu (%llu bytes)\n", (unsigned long long)(count - outside), (unsigned long long)taken_total, (unsigned long long)distinct, (unsigned long long)distinct_bytes);
    static const char* layout_names[LAYOUTS] = { "as built", "run code packed", "hot code packed first" };
    for (int l = 0; l < LAYOUTS; l += 1)
    {
        for (int s = 0; s < SHAPES; s += 1)
        {
            const Model* m = &models[l][s];
            printf("%-22s %-26s lookups %9llu misses %9llu (%5.2f%%) episodes %9llu from the decoders %10llu (%5.2f%%) ic reads %9llu ic misses %8llu\n", layout_names[l], m->name,
                   (unsigned long long)m->lookups, (unsigned long long)m->misses, 100.0 * (double)m->misses / (double)m->lookups, (unsigned long long)m->episodes,
                   (unsigned long long)m->from_decoder, 100.0 * (double)m->from_decoder / (double)(m->from_decoder + m->from_cache), (unsigned long long)m->ic_reads, (unsigned long long)m->ic_misses);
        }
    }
    char path[512];
    snprintf(path, sizeof(path), "%s.functions.txt", argv[4]);
    FILE* out = fopen(path, "w");
    fprintf(out, "function instructions distinct taken lookups misses decoded ic_misses packed_misses packed_decoded packed_ic_misses\n");
    uint64_t* f_distinct = calloc(nfuncs + 1, 8);
    for (uint32_t b = 0; b < span; b += 1) { if (exec[b]) { f_distinct[fidx[b]] += 1; } }
    for (uint32_t f = 0; f <= nfuncs; f += 1)
    {
        if (f_instr[f] != 0)
        {
            const Model* m = &models[0][0]; const Model* k = &models[1][0];
            fprintf(out, "%s %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu\n", f == 0 ? "?" : funcs[f - 1].name, (unsigned long long)f_instr[f], (unsigned long long)f_distinct[f], (unsigned long long)f_taken[f],
                    (unsigned long long)m->f_lookups[f], (unsigned long long)m->f_misses[f], (unsigned long long)m->f_decoded[f], (unsigned long long)m->f_ic_misses[f],
                    (unsigned long long)k->f_misses[f], (unsigned long long)k->f_decoded[f], (unsigned long long)k->f_ic_misses[f]);
        }
    }
    fclose(out);
    // every executed instruction's count, for layouts made outside
    snprintf(path, sizeof(path), "%s.counts.txt", argv[4]);
    out = fopen(path, "w");
    for (uint32_t b = 0; b < span; b += 1) { if (exec[b]) { fprintf(out, "%x %u %u\n", b + text_lo, exec[b], ilen[b]); } }
    fclose(out);
    return 0;
}
