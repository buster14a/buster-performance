// Joins a memtrace.so trace with the engine's layout: bytes loaded and stored by stage and by named buffer.
// usage: analyze PREFIX ENGINE_LAYOUT TILE_LAYOUT NM_FILE ENG_ADDR_HEX SRC_BYTES [top]
// ENGINE_LAYOUT / TILE_LAYOUT: gdb `ptype /o`; NM_FILE: `nm -S --defined-only`.
#define _GNU_SOURCE
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NSTAGE 10u
#define MAX_RANGES 8192u
#define MAX_NAMES 4096u

typedef struct Rec
{
    uint64_t key;
    uint64_t bload;
    uint64_t bstore;
    uint64_t rmask;
    uint64_t wmask;
    uint32_t nload;
    uint32_t nstore;
    uint32_t l1_fills;
    uint32_t l2_fills;
    uint32_t l3_fills;
    uint32_t pad;
} Rec;

typedef struct Range
{
    uint64_t start;
    uint64_t end;
    uint32_t name;
} Range;

typedef struct Level
{
    Range r[MAX_RANGES];
    uint32_t n;
} Level;

typedef struct Agg
{
    uint64_t nload;
    uint64_t bload;
    uint64_t nstore;
    uint64_t bstore;
    uint64_t lines_r;
    uint64_t lines_w;
    uint64_t ubytes_r;
    uint64_t ubytes_w;
    uint64_t lines_any;
    uint64_t pages_first;
    uint64_t l1_fills;
    uint64_t l2_fills;
    uint64_t l3_fills;
} Agg;

static const char* const stage_names[NSTAGE] = { "READ", "LEX", "INTERN", "PP", "STRUCT", "FILE_SCOPE", "FUNC_BODY", "ENCODE", "ELF_WRITE", "START" };
static char* names[MAX_NAMES];
static uint32_t name_count;
static Level lv_field, lv_sym, lv_ptr, lv_map;
static Agg by_stage[NSTAGE];
static Agg by_region[MAX_NAMES];
static Agg by_both[NSTAGE][MAX_NAMES];
static Agg total;

static uint32_t name_id(const char* s)
{
    uint32_t result = name_count;
    for (uint32_t i = 0u; i < name_count; i += 1u)
    {
        if (strcmp(names[i], s) == 0)
        {
            result = i;
            break;
        }
    }
    if (result == name_count)
    {
        if (name_count == MAX_NAMES)
        {
            fprintf(stderr, "too many names\n");
            exit(1);
        }
        names[name_count++] = strdup(s);
    }
    return result;
}

static void level_add(Level* lv, uint64_t start, uint64_t end, const char* name)
{
    if (end > start)
    {
        if (lv->n == MAX_RANGES)
        {
            fprintf(stderr, "too many ranges\n");
            exit(1);
        }
        lv->r[lv->n].start = start;
        lv->r[lv->n].end = end;
        lv->r[lv->n].name = name_id(name);
        lv->n += 1u;
    }
}

static int range_cmp(const void* a, const void* b)
{
    const Range* const x = a;
    const Range* const y = b;
    return x->start < y->start ? -1 : (x->start > y->start ? 1 : 0);
}

static const Range* level_find(const Level* lv, uint64_t addr)
{
    const Range* result = NULL;
    uint32_t lo = 0u;
    uint32_t hi = lv->n;
    while (lo < hi)
    {
        const uint32_t mid = (lo + hi) / 2u;
        if (lv->r[mid].start <= addr)
        {
            lo = mid + 1u;
        }
        else
        {
            hi = mid;
        }
    }
    if (lo != 0u && addr < lv->r[lo - 1u].end)
    {
        result = &lv->r[lo - 1u];
    }
    return result;
}

// Fields of a gdb `ptype /o` layout at the struct's top level, as ranges based at base.
static void add_layout(const char* path, uint64_t base, const char* prefix, uint64_t min_size, uint64_t total_size)
{
    FILE* const f = fopen(path, "r");
    if (f == NULL)
    {
        fprintf(stderr, "cannot open %s\n", path);
        exit(1);
    }
    char line[1024];
    char small[256];
    snprintf(small, sizeof(small), "%s.(small fields)", prefix);
    level_add(&lv_field, base, base + total_size, small);
    while (fgets(line, sizeof(line), f) != NULL)
    {
        unsigned long long off;
        unsigned long long size;
        int consumed = 0;
        if (sscanf(line, "/* %llu | %llu */%n", &off, &size, &consumed) == 2 && strncmp(line + consumed, "    ", 4) == 0 && line[consumed + 4] != ' ')
        {
            char* semi = strrchr(line, ';');
            if (semi != NULL && size >= min_size)
            {
                *semi = '\0';
                char* end = semi;
                char* br = strchr(line + consumed, '[');
                if (br != NULL)
                {
                    *br = '\0';
                    end = br;
                }
                char* p = end;
                while (p > line + consumed && p[-1] != ' ' && p[-1] != '*')
                {
                    p -= 1;
                }
                char name[512];
                snprintf(name, sizeof(name), "%s.%s", prefix, p);
                level_add(&lv_field, base + off, base + off + size, name);
            }
        }
    }
    fclose(f);
}

static bool is_pin_path(const char* p)
{
    return strstr(p, "pinkit") != NULL || strstr(p, "/pin") != NULL || strstr(p, "memtrace") != NULL || strstr(p, ".so") != NULL;
}

static void agg_add(Agg* a, const Rec* r)
{
    a->nload += r->nload;
    a->bload += r->bload;
    a->nstore += r->nstore;
    a->bstore += r->bstore;
    a->l1_fills += r->l1_fills;
    a->l2_fills += r->l2_fills;
    a->l3_fills += r->l3_fills;
}

static int rec_cmp(const void* a, const void* b)
{
    const Rec* const x = a;
    const Rec* const y = b;
    return x->key < y->key ? -1 : (x->key > y->key ? 1 : 0);
}

static uint32_t region_of(uint64_t addr)
{
    const Range* r = level_find(&lv_field, addr);
    // The whole-struct range is the fallback; a later, more specific field range starting at or before addr wins.
    if (r == NULL)
    {
        r = level_find(&lv_sym, addr);
    }
    if (r == NULL)
    {
        r = level_find(&lv_ptr, addr);
    }
    if (r == NULL)
    {
        r = level_find(&lv_map, addr);
    }
    return r != NULL ? r->name : name_id("(unmapped)");
}

static int order_cmp_region(const void* a, const void* b)
{
    const uint32_t x = *(const uint32_t*)a;
    const uint32_t y = *(const uint32_t*)b;
    const uint64_t vx = by_region[x].bload + by_region[x].bstore;
    const uint64_t vy = by_region[y].bload + by_region[y].bstore;
    return vx > vy ? -1 : (vx < vy ? 1 : 0);
}

int main(int argc, char** argv)
{
    if (argc < 7)
    {
        fprintf(stderr, "usage: analyze PREFIX ENGINE_LAYOUT TILE_LAYOUT NM_FILE ENG_ADDR_HEX SRC_BYTES [top]\n");
        return 1;
    }
    const char* const prefix = argv[1];
    const uint64_t eng_base = strtoull(argv[5], NULL, 16);
    const double src_bytes = strtod(argv[6], NULL);
    const uint32_t top = argc > 7 ? (uint32_t)strtoul(argv[7], NULL, 10) : 40u;
    char path[1024];
    char line[4096];

    // 1. mappings
    snprintf(path, sizeof(path), "%s.maps", prefix);
    FILE* f = fopen(path, "r");
    while (f != NULL && fgets(line, sizeof(line), f) != NULL)
    {
        unsigned long long a;
        unsigned long long b;
        char perms[8];
        char file[2048] = "";
        if (sscanf(line, "%llx-%llx %7s %*s %*s %*s %2047[^\n]", &a, &b, perms, file) >= 3)
        {
            char name[2200];
            if (file[0] == '\0')
            {
                snprintf(name, sizeof(name), "anon@%llx(%lluK)", a, (b - a) >> 10);
            }
            else if (file[0] == '[')
            {
                snprintf(name, sizeof(name), "%s", file);
            }
            else
            {
                const char* slash = strrchr(file, '/');
                snprintf(name, sizeof(name), "file:%s%s", slash != NULL ? slash + 1 : file, is_pin_path(file) ? "(pin)" : "");
            }
            level_add(&lv_map, a, b, name);
        }
    }
    if (f != NULL)
    {
        fclose(f);
    }
    // 2. static symbols
    f = fopen(argv[4], "r");
    while (f != NULL && fgets(line, sizeof(line), f) != NULL)
    {
        unsigned long long a;
        unsigned long long sz;
        char type;
        char sym[1024];
        if (sscanf(line, "%llx %llx %c %1023s", &a, &sz, &type, sym) == 4 && strchr("bBdDrR", type) != NULL && strcmp(sym, "eng") != 0)
        {
            char name[1100];
            snprintf(name, sizeof(name), "static:%s", sz >= 4096u ? sym : (strchr("rR", type) != NULL ? "(small rodata)" : "(small data/bss)"));
            level_add(&lv_sym, a, a + sz, name);
        }
    }
    if (f != NULL)
    {
        fclose(f);
    }
    // 3. engine fields, tile fields
    add_layout(argv[2], eng_base, "eng", 2048u, 423168u);
    uint64_t tile = 0u;
    uint64_t lazy_tile = 0u;
    // 4. pointer slots
    snprintf(path, sizeof(path), "%s.slots", prefix);
    f = fopen(path, "r");
    static struct { uint64_t v; char name[256]; } ptrs[1024];
    uint32_t np = 0u;
    while (f != NULL && fgets(line, sizeof(line), f) != NULL)
    {
        char nm[256];
        unsigned long long slot;
        unsigned long long v;
        if (sscanf(line, "%255s %llx %llx", nm, &slot, &v) == 3 && v != 0u)
        {
            if (strcmp(nm, "tile") == 0)
            {
                tile = v;
            }
            else if (strcmp(nm, "lazy_tile") == 0)
            {
                lazy_tile = v;
            }
            ptrs[np].v = v;
            snprintf(ptrs[np].name, sizeof(ptrs[np].name), "%s", nm);
            np += 1u;
        }
    }
    if (f != NULL)
    {
        fclose(f);
    }
    if (tile != 0u)
    {
        add_layout(argv[3], tile, "tile", 64u, 2375552u);
    }
    if (lazy_tile != 0u)
    {
        add_layout(argv[3], lazy_tile, "lazy_tile", 64u, 2375552u);
    }
    qsort(lv_map.r, lv_map.n, sizeof(Range), range_cmp);
    // sort pointers by value
    for (uint32_t i = 1u; i < np; i += 1u)
    {
        for (uint32_t j = i; j > 0u && ptrs[j].v < ptrs[j - 1u].v; j -= 1u)
        {
            const __typeof__(ptrs[0]) t = ptrs[j];
            ptrs[j] = ptrs[j - 1u];
            ptrs[j - 1u] = t;
        }
    }
    for (uint32_t i = 0u; i < np;)
    {
        const uint64_t v = ptrs[i].v;
        const bool inside_struct = (v >= eng_base && v < eng_base + 423168u) || (tile != 0u && v > tile && v < tile + 2375552u) ||
                                   (lazy_tile != 0u && v > lazy_tile && v < lazy_tile + 2375552u);
        char name[1024] = "";
        uint32_t j = i;
        while (j < np && ptrs[j].v == v)
        {
            if (strlen(name) + strlen(ptrs[j].name) + 2u < sizeof(name))
            {
                strcat(name, name[0] != '\0' ? "=" : "");
                strcat(name, ptrs[j].name);
            }
            j += 1u;
        }
        if (!inside_struct && v != tile && v != lazy_tile)
        {
            const Range* const m = level_find(&lv_map, v);
            uint64_t end = m != NULL ? m->end : v + 4096u;
            for (uint32_t k = j; k < np; k += 1u)
            {
                const uint64_t w = ptrs[k].v;
                const bool w_inside = (w >= eng_base && w < eng_base + 423168u);
                if (!w_inside && w > v)
                {
                    if (w < end)
                    {
                        end = w;
                    }
                    break;
                }
            }
            char full[1100];
            snprintf(full, sizeof(full), "->%s", name);
            level_add(&lv_ptr, v, end, full);
        }
        i = j;
    }
    qsort(lv_ptr.r, lv_ptr.n, sizeof(Range), range_cmp);
    qsort(lv_sym.r, lv_sym.n, sizeof(Range), range_cmp);
    // Field level: the whole-struct fallbacks overlap their fields; resolve by splitting into a flat list.
    {
        static Range flat[MAX_RANGES];
        uint32_t nf = 0u;
        qsort(lv_field.r, lv_field.n, sizeof(Range), range_cmp);
        // Fallback ranges are the widest; walk every range and emit, for fallbacks, the gaps between specific fields.
        for (uint32_t i = 0u; i < lv_field.n; i += 1u)
        {
            const Range whole = lv_field.r[i];
            const bool is_fallback = strstr(names[whole.name], "(small fields)") != NULL;
            if (!is_fallback)
            {
                flat[nf++] = whole;
            }
            else
            {
                uint64_t at = whole.start;
                for (uint32_t k = 0u; k < lv_field.n; k += 1u)
                {
                    const Range s = lv_field.r[k];
                    if (k != i && s.start >= whole.start && s.end <= whole.end && strstr(names[s.name], "(small fields)") == NULL)
                    {
                        if (s.start > at)
                        {
                            flat[nf].start = at;
                            flat[nf].end = s.start;
                            flat[nf].name = whole.name;
                            nf += 1u;
                        }
                        if (s.end > at)
                        {
                            at = s.end;
                        }
                    }
                }
                if (whole.end > at)
                {
                    flat[nf].start = at;
                    flat[nf].end = whole.end;
                    flat[nf].name = whole.name;
                    nf += 1u;
                }
            }
        }
        memcpy(lv_field.r, flat, (size_t)nf * sizeof(Range));
        lv_field.n = nf;
        qsort(lv_field.r, lv_field.n, sizeof(Range), range_cmp);
    }

    // 5. records
    snprintf(path, sizeof(path), "%s.lines", prefix);
    f = fopen(path, "rb");
    if (f == NULL)
    {
        fprintf(stderr, "cannot open %s\n", path);
        return 1;
    }
    fseek(f, 0, SEEK_END);
    const size_t nrec = (size_t)ftell(f) / sizeof(Rec);
    fseek(f, 0, SEEK_SET);
    Rec* const recs = malloc(nrec * sizeof(Rec));
    if (fread(recs, sizeof(Rec), nrec, f) != nrec)
    {
        fprintf(stderr, "short read\n");
        return 1;
    }
    fclose(f);
    qsort(recs, nrec, sizeof(Rec), rec_cmp);
    for (size_t i = 0u; i < nrec;)
    {
        const uint64_t ln = recs[i].key >> 4;
        const uint32_t region = region_of(ln << 6);
        uint64_t rmask = 0u;
        uint64_t wmask = 0u;
        size_t j = i;
        while (j < nrec && (recs[j].key >> 4) == ln)
        {
            const Rec* const r = &recs[j];
            const uint32_t stage = (uint32_t)(r->key & 15u);
            Agg* const targets[4] = { &by_stage[stage], &by_region[region], &by_both[stage][region], &total };
            for (uint32_t t = 0u; t < 4u; t += 1u)
            {
                agg_add(targets[t], r);
            }
            // Per-stage footprints: lines and distinct bytes this stage touched.
            Agg* const st[2] = { &by_stage[stage], &by_both[stage][region] };
            for (uint32_t t = 0u; t < 2u; t += 1u)
            {
                st[t]->lines_r += r->rmask != 0u;
                st[t]->lines_w += r->wmask != 0u;
                st[t]->lines_any += 1u;
                st[t]->ubytes_r += (uint64_t)__builtin_popcountll(r->rmask);
                st[t]->ubytes_w += (uint64_t)__builtin_popcountll(r->wmask);
            }
            rmask |= r->rmask;
            wmask |= r->wmask;
            j += 1u;
        }
        Agg* const gl[2] = { &by_region[region], &total };
        for (uint32_t t = 0u; t < 2u; t += 1u)
        {
            gl[t]->lines_r += rmask != 0u;
            gl[t]->lines_w += wmask != 0u;
            gl[t]->lines_any += 1u;
            gl[t]->ubytes_r += (uint64_t)__builtin_popcountll(rmask);
            gl[t]->ubytes_w += (uint64_t)__builtin_popcountll(wmask);
        }
        i = j;
    }
    // 6. first-touch pages
    snprintf(path, sizeof(path), "%s.pages", prefix);
    f = fopen(path, "r");
    while (f != NULL && fgets(line, sizeof(line), f) != NULL)
    {
        unsigned long long page;
        unsigned stage;
        unsigned is_write;
        if (sscanf(line, "%llx %u %u", &page, &stage, &is_write) == 3 && stage < NSTAGE)
        {
            const uint32_t region = region_of(page);
            by_stage[stage].pages_first += 1u;
            by_region[region].pages_first += 1u;
            by_both[stage][region].pages_first += 1u;
            total.pages_first += 1u;
        }
    }
    if (f != NULL)
    {
        fclose(f);
    }

    printf("## by stage (per source byte = / %.0f)\n", src_bytes);
    printf("stage\tloads\tload_B\tstores\tstore_B\tload_B/src\tstore_B/src\tuniq_rd_B\tuniq_wr_B\tlines_rd\tlines_wr\tlines_any\tpages_first\trd_reuse\twr_reuse\twr_line_amp\tl1_fills\tl2_fills\tl3_fills\tl1_fill_B/src\tl2_fill_B/src\n");
    for (uint32_t s = 0u; s <= NSTAGE; s += 1u)
    {
        const Agg* const a = s < NSTAGE ? &by_stage[s] : &total;
        printf("%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%.3f\t%.3f\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%.2f\t%.2f\t%.2f\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%.3f\t%.3f\n",
               s < NSTAGE ? stage_names[s] : "TOTAL", a->nload, a->bload, a->nstore, a->bstore, (double)a->bload / src_bytes, (double)a->bstore / src_bytes,
               a->ubytes_r, a->ubytes_w, a->lines_r, a->lines_w, a->lines_any, a->pages_first, a->ubytes_r != 0u ? (double)a->bload / (double)a->ubytes_r : 0.0,
               a->ubytes_w != 0u ? (double)a->bstore / (double)a->ubytes_w : 0.0, a->ubytes_w != 0u ? 64.0 * (double)a->lines_w / (double)a->ubytes_w : 0.0,
               a->l1_fills, a->l2_fills, a->l3_fills, 64.0 * (double)a->l1_fills / src_bytes, 64.0 * (double)a->l2_fills / src_bytes);
    }
    static uint32_t order[MAX_NAMES];
    for (uint32_t i = 0u; i < name_count; i += 1u)
    {
        order[i] = i;
    }
    qsort(order, name_count, sizeof(uint32_t), order_cmp_region);
    printf("\n## by buffer, all stages (top %u by bytes moved)\n", top);
    printf("buffer\tload_B\tstore_B\tload_B/src\tstore_B/src\tuniq_rd_B\tuniq_wr_B\tlines_rd\tlines_wr\tpages_first\trd_reuse\twr_reuse\twr_line_amp\tl1_fills\tl2_fills\tl3_fills\tloads\tstores\n");
    for (uint32_t k = 0u; k < name_count && k < top; k += 1u)
    {
        const uint32_t i = order[k];
        const Agg* const a = &by_region[i];
        if (a->bload + a->bstore != 0u)
        {
            printf("%s\t%" PRIu64 "\t%" PRIu64 "\t%.3f\t%.3f\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%.2f\t%.2f\t%.2f\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n", names[i], a->bload, a->bstore,
                   (double)a->bload / src_bytes, (double)a->bstore / src_bytes, a->ubytes_r, a->ubytes_w, a->lines_r, a->lines_w, a->pages_first,
                   a->ubytes_r != 0u ? (double)a->bload / (double)a->ubytes_r : 0.0, a->ubytes_w != 0u ? (double)a->bstore / (double)a->ubytes_w : 0.0,
                   a->ubytes_w != 0u ? 64.0 * (double)a->lines_w / (double)a->ubytes_w : 0.0, a->l1_fills, a->l2_fills, a->l3_fills, a->nload, a->nstore);
        }
    }
    printf("\n## stage x buffer (entries of at least 0.5%% of all bytes moved)\n");
    printf("stage\tbuffer\tload_B\tstore_B\tload_B/src\tstore_B/src\tuniq_rd_B\tuniq_wr_B\tlines_rd\tlines_wr\tpages_first\tl1_fills\tl2_fills\tl3_fills\tloads\tstores\n");
    // ANALYZE_ALL_ROWS=1 prints every stage x buffer entry (the floors script reads them).
    const bool all_rows = getenv("ANALYZE_ALL_ROWS") != NULL;
    const uint64_t floor_bytes = all_rows ? 1u : (total.bload + total.bstore) / 200u;
    for (uint32_t s = 0u; s < NSTAGE; s += 1u)
    {
        for (uint32_t k = 0u; k < name_count; k += 1u)
        {
            const uint32_t i = order[k];
            const Agg* const a = &by_both[s][i];
            if (a->bload + a->bstore >= floor_bytes || (!all_rows && a->l1_fills * 100u >= total.l1_fills))
            {
                printf("%s\t%s\t%" PRIu64 "\t%" PRIu64 "\t%.3f\t%.3f\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n", stage_names[s], names[i], a->bload, a->bstore,
                       (double)a->bload / src_bytes, (double)a->bstore / src_bytes, a->ubytes_r, a->ubytes_w, a->lines_r, a->lines_w, a->pages_first, a->l1_fills, a->l2_fills, a->l3_fills, a->nload, a->nstore);
            }
        }
    }
    // 7. what the kernel moved for this process: copies of read() and write(), and the pages it gave zeroed.
    {
        static struct { uint64_t a; uint64_t b; uint32_t kind; } maps_app[512]; // kind 0 anonymous, 1 private file, 2 shared file
        uint32_t nmaps = 0u;
        uint64_t read_bytes = 0u;
        uint64_t read_calls = 0u;
        uint64_t write_bytes = 0u;
        uint64_t marker_reads = 0u;
        snprintf(path, sizeof(path), "%s.sys", prefix);
        f = fopen(path, "r");
        while (f != NULL && fgets(line, sizeof(line), f) != NULL)
        {
            unsigned stage;
            unsigned long long nr;
            unsigned long long a[6];
            unsigned long long ret;
            if (sscanf(line, "%u %llu %llx %llx %llx %llx %llx %llx %llx", &stage, &nr, &a[0], &a[1], &a[2], &a[3], &a[4], &a[5], &ret) == 9)
            {
                const bool failed = ret > UINT64_C(0xfffffffffffff000);
                if ((nr == 0u || nr == 17u) && !failed)
                {
                    if (nr == 0u && a[2] == 24u)
                    {
                        marker_reads += 1u;
                    }
                    else
                    {
                        read_bytes += ret;
                        read_calls += 1u;
                    }
                }
                else if ((nr == 1u || nr == 18u || nr == 20u) && !failed)
                {
                    write_bytes += ret;
                }
                else if (nr == 9u && !failed && nmaps < 512u)
                {
                    maps_app[nmaps].a = ret;
                    maps_app[nmaps].b = ret + a[1];
                    maps_app[nmaps].kind = (a[3] & 0x20u) != 0u ? 0u : ((a[3] & 1u) != 0u ? 2u : 1u);
                    nmaps += 1u;
                }
            }
        }
        if (f != NULL)
        {
            fclose(f);
        }
        uint64_t thp_kb = 0u;
        uint64_t anon_small_kb = 0u;
        uint64_t image_dirty_kb = 0u;
        uint64_t file_private_kb = 0u;
        uint64_t file_shared_kb = 0u;
        snprintf(path, sizeof(path), "%s.smaps", prefix);
        f = fopen(path, "r");
        unsigned long long ma = 0u;
        unsigned long long mb = 0u;
        char mpath[2048] = "";
        uint64_t rss = 0u;
        uint64_t huge = 0u;
        uint64_t pdirty = 0u;
        while (f != NULL && fgets(line, sizeof(line), f) != NULL)
        {
            unsigned long long x;
            unsigned long long y;
            unsigned long long kb;
            char file[2048] = "";
            if (sscanf(line, "%llx-%llx %*s %*s %*s %*s %2047[^\n]", &x, &y, file) >= 2 && strchr(line, '-') != NULL && line[0] != 'V' && strstr(line, " kB") == NULL)
            {
                ma = x;
                mb = y;
                snprintf(mpath, sizeof(mpath), "%s", file);
                rss = 0u;
                huge = 0u;
                pdirty = 0u;
            }
            else if (sscanf(line, "Rss: %llu kB", &kb) == 1)
            {
                rss = kb;
            }
            else if (sscanf(line, "AnonHugePages: %llu kB", &kb) == 1)
            {
                huge = kb;
            }
            else if (sscanf(line, "Private_Dirty: %llu kB", &kb) == 1)
            {
                pdirty = kb;
            }
            else if (strncmp(line, "VmFlags:", 8) == 0)
            {
                // The latest app mmap that covers the mapping decides its kind (a MAP_FIXED file over an arena).
                int kind = -1;
                for (uint32_t i = 0u; i < nmaps; i += 1u)
                {
                    if (ma >= maps_app[i].a && ma < maps_app[i].b)
                    {
                        kind = (int)maps_app[i].kind;
                    }
                }
                const bool image = ma < UINT64_C(0x10000000) || strcmp(mpath, "[stack]") == 0;
                if (kind == 0 || (kind < 0 && image && mpath[0] != '/'))
                {
                    thp_kb += huge;
                    anon_small_kb += pdirty - (huge < pdirty ? huge : pdirty);
                }
                else if (kind < 0 && image)
                {
                    image_dirty_kb += pdirty;
                }
                else if (kind == 1)
                {
                    file_private_kb += rss;
                }
                else if (kind == 2)
                {
                    file_shared_kb += rss;
                }
            }
        }
        if (f != NULL)
        {
            fclose(f);
        }
        const uint64_t zeroed = (thp_kb + anon_small_kb) << 10;
        printf("\n## kernel (this process's mappings at exit; copies from the system-call log)\n");
        printf("item\tbytes\tper_src_byte\n");
        printf("huge pages given zeroed\t%" PRIu64 "\t%.3f\n", thp_kb << 10, (double)(thp_kb << 10) / src_bytes);
        printf("4 KiB anonymous pages given zeroed\t%" PRIu64 "\t%.3f\n", anon_small_kb << 10, (double)(anon_small_kb << 10) / src_bytes);
        printf("zeroed in all\t%" PRIu64 "\t%.3f\n", zeroed, (double)zeroed / src_bytes);
        printf("image pages copied on write\t%" PRIu64 "\t%.3f\n", image_dirty_kb << 10, (double)(image_dirty_kb << 10) / src_bytes);
        printf("file pages mapped, not copied (source)\t%" PRIu64 "\t%.3f\n", file_private_kb << 10, (double)(file_private_kb << 10) / src_bytes);
        printf("shared file pages mapped (object)\t%" PRIu64 "\t%.3f\n", file_shared_kb << 10, (double)(file_shared_kb << 10) / src_bytes);
        printf("read() copies (%" PRIu64 " calls)\t%" PRIu64 "\t%.3f\n", read_calls, read_bytes, (double)read_bytes / src_bytes);
        printf("write() copies\t%" PRIu64 "\t%.3f\n", write_bytes, (double)write_bytes / src_bytes);
        printf("stage-marker reads excluded\t%" PRIu64 "\t0\n", marker_reads * 24u);
        printf("user lines dirtied x 64\t%" PRIu64 "\t%.3f\n", total.lines_w * 64u, (double)(total.lines_w * 64u) / src_bytes);
    }

    printf("\n## first-touch pages by buffer (at least 16 pages)\n");
    printf("buffer\tpages_first\tKiB\tlines_any\ttouched_fraction_of_pages\n");
    for (uint32_t k = 0u; k < name_count; k += 1u)
    {
        const uint32_t i = order[k];
        const Agg* const a = &by_region[i];
        if (a->pages_first >= 16u)
        {
            printf("%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%.3f\n", names[i], a->pages_first, a->pages_first * 4u, a->lines_any, (double)a->lines_any / (64.0 * (double)a->pages_first));
        }
    }
    return 0;
}
