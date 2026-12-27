// Join each selected set of definitions with exactly its referenced imports.
// Never repeat a function for size. Feature categories can overlap.
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <errno.h>

typedef struct Entry Entry;
struct Entry
{
    char unit[8];
    unsigned id;
    char name[64];
    long offset;
    long size;
    unsigned original;
    unsigned cbody;
    unsigned buster;
    unsigned body;
    unsigned windows;
    unsigned names;
    unsigned fields;
    unsigned literals;
    unsigned width;
    unsigned features;
    unsigned columns;
    int native;
    int numeric;
    unsigned first;
    unsigned symbol;
    unsigned brace;
    unsigned end;
    char path[512];
    unsigned line;
    unsigned imported;
    unsigned count;
};
typedef struct Group Group;
struct Group
{
    const char* name;
    unsigned count;
    unsigned units;
    unsigned c;
    unsigned cbody;
    unsigned b;
    unsigned bbody;
    unsigned windows;
    unsigned native;
    unsigned declarations;
};
static Group groups[] = {{.name = "all"},     {.name = "1-64"},   {.name = "65-256"},  {.name = "257-1024"}, {.name = "1025-up"},
                         {.name = "pointer"}, {.name = "cast"},   {.name = "vector"},  {.name = "global"},   {.name = "none"},
                         {.name = "native"},  {.name = "bank64"}, {.name = "bank128"}, {.name = "bank256"}};
static Entry entries[32768];
static char calls[524288][64];
static char copy[8388608];
static char* list[65536];
static void check(bool ok, const char* why)
{
    if (!ok)
    {
        perror(why);
        exit(2);
    }
}
static FILE* open_file(const char* name, const char* mode)
{
    FILE* f = fopen(name, mode);
    check(f != NULL, name);
    return f;
}
static unsigned read_entries(void)
{
    FILE* facts = open_file("facts.tsv", "r");
    FILE* imports = open_file("imports.tsv", "r");
    unsigned n = 0, used = 0;
    for (;;)
    {
        check(n < 32768, "capacity");
        Entry* e = &entries[n];
        int got = fscanf(facts, "%7s%u%63s%ld%ld%u%u%u%u%u%u%u%u%u%u%u%d%d%u%u%u%u%511s%u", e->unit, &e->id, e->name, &e->offset, &e->size, &e->original,
                         &e->cbody, &e->buster, &e->body, &e->windows, &e->names, &e->fields, &e->literals, &e->width, &e->features, &e->columns, &e->native,
                         &e->numeric, &e->first, &e->symbol, &e->brace, &e->end, e->path, &e->line);
        if (got == EOF)
        {
            break;
        }
        check(got == 24 && e->id < 32768 && e->size > 0 && (size_t)e->size < sizeof(copy), "facts");
        unsigned id;
        check(fscanf(imports, "%*s%u%*s%u", &id, &e->count) == 2 && id == e->id && e->count <= 524288 - used, "imports");
        e->imported = used;
        for (unsigned j = 0; j < e->count; ++j)
        {
            check(fscanf(imports, "%63s", calls[used++]) == 1, "call");
        }
        ++n;
    }
    fclose(facts);
    fclose(imports);
    return n;
}
static bool selected(const Entry* e, unsigned g)
{
    unsigned width = e->names;
    if (e->fields > width)
    {
        width = e->fields;
    }
    if (e->literals > width)
    {
        width = e->literals;
    }
    unsigned bin = 1 + (e->cbody > 64) + (e->cbody > 256) + (e->cbody > 1024);
    unsigned bank = 11 + (width > 64) + (width > 128);
    bool keep = !g || g == bin || g == bank || (g >= 5 && g <= 8 && (e->features & (1u << (g - 5)))) || (g == 9 && !e->features) || (g == 10 && e->native);
    return keep;
}
static int compare(const void* a, const void* b)
{
    return strcmp(*(const char* const*)a, *(const char* const*)b);
}
static void batch(FILE* text, FILE* files, unsigned lo, unsigned hi, unsigned index)
{
    Group* g = &groups[index];
    unsigned used = 0, count = 0;
    for (unsigned j = lo; j < hi; ++j)
    {
        Entry* e = &entries[j];
        if (selected(e, index))
        {
            ++count;
            for (unsigned k = 0; k < e->count; ++k)
            {
                check(used < 65536, "imports");
                list[used++] = calls[e->imported + k];
            }
        }
    }
    if (count)
    {
        char path[256];
        snprintf(path, sizeof(path), "%s/%s.bbb", g->name, entries[lo].unit);
        FILE* out = open_file(path, "w");
        fprintf(files, "%s\t%u\n", entries[lo].unit, count);
        ++g->units;
        qsort(list, used, sizeof(list[0]), compare);
        for (unsigned j = 0; j < used; ++j)
        {
            if (!j || strcmp(list[j - 1], list[j]))
            {
                if (!strncmp(list[j], "bits_", 5))
                {
                    bool pair = !strncmp(list[j] + 5, "low", 3);
                    const char* word = strstr(list[j], "64") ? "u64" : "u32";
                    fprintf(out, "code %s[pure] : fn (x: %s%s) %s;\n", list[j], word, pair ? ", n: u32" : "", pair ? word : "s32");
                    g->declarations += pair ? 18 : 14;
                    continue;
                }
                if (list[j][0] == 'b')
                {
                    unsigned k = lo;
                    while (k < hi && strcmp(list[j] + 2, entries[k].name))
                    {
                        ++k;
                    }
                    check(k < hi, "local callee");
                    if (!selected(&entries[k], index))
                    {
                        Entry* e = &entries[k];
                        check(!fseek(text, e->offset, SEEK_SET) && fread(copy, 1, (size_t)e->size, text) == (size_t)e->size, "signature");
                        copy[e->size] = 0;
                        char* colon = strchr(copy, ':');
                        char* end = strchr(copy, '{');
                        check(colon && end && colon < end, "prototype");
                        *end = 0;
                        fprintf(out, "code %s[pure] %s;\n", list[j], colon);
                        g->declarations += e->buster - e->body + 2;
                    }
                    continue;
                }
                int n = list[j][3] - '0';
                fprintf(out, "code %s[pure] : fn (", list[j]);
                for (int k = 0; k < n; ++k)
                {
                    fprintf(out, "%sa%d: u32", k ? ", " : "", k);
                }
                fprintf(out, ") u32;\n");
                g->declarations += 11 + 4 * n - (n > 0);
            }
        }
        snprintf(path, sizeof(path), "%s/%s.ids", g->name, entries[lo].unit);
        FILE* ids = open_file(path, "w");
        for (unsigned j = lo; j < hi; ++j)
        {
            Entry* e = &entries[j];
            if (selected(e, index))
            {
                check(!fseek(text, e->offset, SEEK_SET) && fread(copy, 1, (size_t)e->size, text) == (size_t)e->size, "body");
                check(fwrite(copy, 1, (size_t)e->size, out) == (size_t)e->size, "write");
                fprintf(ids, "%u\t%s\t%u\t%u\t%u\t%u\n", e->id, e->name, e->first, e->symbol, e->brace, e->end);
                g->count++;
                g->c += e->original;
                g->cbody += e->cbody;
                g->b += e->buster;
                g->bbody += e->body;
                g->windows += e->windows;
                g->native += e->native;
                if (e->columns)
                {
                    g->declarations += 6 + 4 * e->columns;
                }
            }
        }
        check(!fclose(out) && !fclose(ids), "close");
    }
}
int main(void)
{
    unsigned total = read_entries();
    FILE* text = open_file("bodies.bbb", "rb");
    puts("set\tunits\tfunctions\toriginal_def\tbuster_def\tbuster_decls\toriginal_body\tbuster_body\twindows\tfill_pct\tnative_candidates");
    for (unsigned i = 0; i < sizeof(groups) / sizeof(*groups); ++i)
    {
        Group* g = &groups[i];
        check(!mkdir(g->name, 0700) || errno == EEXIST, g->name);
        char path[256];
        snprintf(path, sizeof(path), "%s/list", g->name);
        FILE* files = open_file(path, "w");
        for (unsigned j = 0; j < total;)
        {
            unsigned lo = j++;
            while (j < total && !strcmp(entries[j].unit, entries[lo].unit))
            {
                ++j;
            }
            batch(text, files, lo, j, i);
        }
        fclose(files);
        printf("%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%.3f\t%u\n", g->name, g->units, g->count, g->c, g->b, g->declarations, g->cbody, g->bbody, g->windows,
               g->windows ? 100.0 * g->bbody / (64 * g->windows) : 0, g->native);
    }
    fclose(text);
    return 0;
}
