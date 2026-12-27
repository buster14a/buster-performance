// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Recompute the two input digests from the published tables, never opening
// paths or executing commands named there. Inventory.c checks expected sets
// and equality. This only tests internal consistency, not authenticity.
#include <openssl/evp.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Record Record;
struct Record
{
    char name[96];
    char command[65];
    char dependency[65];
    unsigned count;
    bool saw_command;
    bool saw_dependencies;
};

typedef struct Row Row;
struct Row
{
    const char* name;
    const char* arch;
    const char* sanitizer;
    const char* tier;
};

static const Row rows[] = {
    { "w1", "vector", "(unset)", "zen5" },
    { "second", "vector", "(unset)", "v3" },
    { "v3-1", "v3", "none", "v3" },
    { "v3-2", "v3", "none", "v3" },
    { "v3-3", "v3", "memory", "v3" },
    { "v3-4", "v3", "thread", "v3" },
    { "w2", "vector", "(unset)", "zen5" },
    { "m1", "vector", "memory", "zen5" },
    { "t1", "vector", "thread", "zen5" },
    { "shadow", "vector", "(unset)", "v3" },
};
#define BUSTER_ROWS (sizeof(rows) / sizeof(rows[0]))
#define BUSTER_FILES 1024
#define BUSTER_TARGETS 30
static char files[BUSTER_FILES][1024];
static unsigned file_count;
static Record records[BUSTER_ROWS][BUSTER_TARGETS];
static unsigned counts[BUSTER_ROWS];
static char bytes[1024 * 1024];
static size_t used;

static void check(bool valid, const char* message)
{
    if (!valid)
    {
        fprintf(stderr, "cannot verify %s\n", message);
        exit(1);
    }
}

static FILE* open_table(const char* name, const char* suffix)
{
    char path[128];
    snprintf(path, sizeof(path), "%s%s.tsv", name, suffix);
    FILE* file = fopen(path, "r");
    check(file != NULL, path);
    return file;
}

static unsigned split(FILE* file, char** cells, unsigned capacity)
{
    static char line[32768];
    unsigned count = 0;
    if (fgets(line, sizeof(line), file))
    {
        const size_t n = strlen(line);
        check(n > 1 && line[n - 1] == '\n', "line ending");
        line[n - 1] = 0;
        char* start = line;
        for (char* p = line; p < line + n; ++p)
        {
            if (*p == '\t' || *p == 0)
            {
                check(count < capacity && p != start, "columns");
                *p = 0;
                cells[count++] = start;
                start = p + 1;
            }
        }
    }
    else
    {
        check(!ferror(file) && !fclose(file), "end of file");
    }
    return count;
}

static unsigned number(const char* text, unsigned limit)
{
    char* end;
    const unsigned long n = strtoul(text, &end, 10);
    check(*text >= '1' && *text <= '9' && *end == 0 && n > 0 && n <= limit, "index or count");
    return (unsigned)n;
}

static void field(const char* text)
{
    const size_t n = strlen(text) + 1;
    check(n <= sizeof(bytes) - used, "digest input length");
    memcpy(bytes + used, text, n);
    used += n;
}

static void verify(const char* hex, const char* name)
{
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned size;
    check(EVP_Digest(bytes, used, hash, &size, EVP_sha256(), NULL) && size == 32, "SHA-256");
    const char* digits = "0123456789abcdef";
    for (unsigned i = 0; i < size; i += 1)
    {
        check(digits[hash[i] >> 4] == hex[2 * i] && digits[hash[i] & 15] == hex[2 * i + 1], name);
    }
    used = 0;
}

static Record* target(unsigned row, const char* name)
{
    unsigned i = 0;
    while (i < counts[row] && strcmp(records[row][i].name, name))
    {
        i += 1;
    }
    check(i < counts[row], name);
    return &records[row][i];
}

static void commands(unsigned row)
{
    FILE* table = open_table(rows[row].name, ".inputs");
    char* c[256];
    unsigned n;
    while ((n = split(table, c, 6)))
    {
        check(n == 6 && counts[row] < BUSTER_TARGETS, "inputs");
        Record* r = &records[row][counts[row]++];
        check(strlen(c[0]) < sizeof(r->name), "target");
        strcpy(r->name, c[0]);
        if (strcmp(c[1], "link"))
        {
            check(strlen(c[1]) == 64 && strlen(c[3]) == 64 && strlen(c[4]) == 64, r->name);
            strcpy(r->command, c[1]);
            strcpy(r->dependency, c[3]);
            r->count = number(c[2], BUSTER_FILES);
        }
    }
    table = open_table(rows[row].name, ".argv");
    const char* dir = !strcmp(rows[row].tier, "v3") && !strcmp(rows[row].arch, "vector") ?
                      "/dev/shm/wf_gates_v3/" : "/dev/shm/wf_gates/";
    while ((n = split(table, c, 256)))
    {
        check(n >= 6 && !strcmp(c[0], "/home/runner/work/buster/buster") &&
              !strcmp(c[1], rows[row].arch) && !strcmp(c[2], rows[row].sanitizer) &&
              !strcmp(c[4], "/home/runner/work/_temp/buster-hosted-tools/llvm-23.1.4/bin/clang"), "context");
        for (unsigned i = 5; i < n; ++i)
        {
            if (!strcmp(c[i], "-o"))
            {
                check(i + 1 < n && !strncmp(c[i + 1], dir, strlen(dir)) && !strcmp(c[3], rows[row].tier), "output");
                Record* r = target(row, c[i + 1] + strlen(dir));
                const char* ext = strrchr(c[i - 1], '.');
                check(ext && !strcmp(ext, r->count ? ".c" : ".o") && !r->saw_command, r->name);
                r->saw_command = true;
                if (r->count)
                {
                    field(c[0]);
                    for (unsigned k = 3; k < n; k += 1)
                    {
                        field(k == i + 1 ? r->name : c[k]);
                    }
                    verify(r->command, r->name);
                }
            }
        }
    }
}

static void dependencies(void)
{
    FILE* table = open_table("files", "");
    char* c[3];
    unsigned n;
    while ((n = split(table, c, 2)))
    {
        check(n == 2 && file_count < BUSTER_FILES && strlen(c[0]) == 64 && *c[1] == '/', "file");
        char* entry = files[file_count++];
        check(65 + strlen(c[1]) < sizeof(files[0]), "path");
        strcpy(entry, c[0]);
        strcpy(entry + 65, c[1]);
    }
    table = open_table("by-target", "");
    while ((n = split(table, c, 3)))
    {
        unsigned row = 0;
        while (row < BUSTER_ROWS && strcmp(rows[row].name, c[0]))
        {
            row += 1;
        }
        check(row < BUSTER_ROWS && n == 3, "dependency row");
        Record* r = target(row, c[1]);
        check(r->count && !r->saw_dependencies && c[2][0] != ',' && !strstr(c[2], ",,") &&
              c[2][strlen(c[2]) - 1] != ',', "dependency list");
        unsigned count = 0;
        for (char* word = strtok(c[2], ","); word; word = strtok(NULL, ","))
        {
            const char* entry = files[number(word, file_count) - 1];
            field(entry + 65);
            field(entry);
            count += 1;
        }
        check(count == r->count, r->name);
        verify(r->dependency, r->name);
        r->saw_dependencies = true;
    }
}

int main(void)
{
    for (unsigned row = 0; row < BUSTER_ROWS; row += 1)
    {
        commands(row);
    }
    dependencies();
    puts("row\tcompiles\tlinks\tdependency_entries");
    for (unsigned row = 0; row < BUSTER_ROWS; row += 1)
    {
        unsigned compiles = 0;
        unsigned entries = 0;
        for (unsigned i = 0; i < counts[row]; i += 1)
        {
            Record* r = &records[row][i];
            check(r->saw_command && r->saw_dependencies == (r->count > 0), r->name);
            compiles += r->count > 0;
            entries += r->count;
        }
        check(compiles > 0, rows[row].name);
        printf("%s\t%u\t%u\t%u\n", rows[row].name, compiles, counts[row] - compiles, entries);
    }
    return ferror(stdout) || fflush(stdout) != 0;
}
