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
        check(feof(file) && !ferror(file), "end of file");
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

// Check the arguments that don't have compile digests as well. These are
// the exact contracts of the two exports, including each link's input file.
static bool moved;

static void link_driver(const char* name, const char* dir, char** c, unsigned n, unsigned output)
{
    const char* const driver[] = { "cc", "opt", "cxx" };
    const char* const object[] = { "wf_cc.o", "wf_opt_cc.o", "wf_cxx.o" };
    bool matched = false;
    for (unsigned i = 0; i < 3; i += 1)
    {
        char program[64];
        char input[128];
        snprintf(program, sizeof(program), "buster-%s%s", moved ? "" : "wf-", driver[i]);
        snprintf(input, sizeof(input), "%s%s", dir, object[i]);
        matched |= !strcmp(name, program) && !strcmp(c[5], input);
    }
    check(matched && n == 12 && output == 6 && !strcmp(c[8], "-static") &&
          !strcmp(c[9], "-Wl,--wrap=__register_frame_info") &&
          !strcmp(c[10], "-Wl,--wrap=__deregister_frame_info") &&
          !strcmp(c[11], "-Wl,-e,wf_cc_start"), "static driver link");
}

enum
{
    ZEN = 1u,
    V3 = 2u,
    RESOURCE = 4u,
    VERIFY = 8u,
    INTERP = 16u,
    SOA = 32u
};

static unsigned side_command(const Row* row, const char* dir, char** c, unsigned n)
{
    const bool v3 = !strcmp(row->tier, "v3");
    const char* inc = "-I/home/runner/work/buster/buster/src";
    const char* const vector_flags[] = {
        "-mgfni", "-mvaes", "-mavx512vbmi", "-mavx512vbmi2", "-mavx512vpopcntdq",
        "-mavx512bitalg", "-mavx512vnni", "-mtune=znver5",
    };
    unsigned bit = 0;
    if (n == 6 && !strcmp(c[5], "-print-resource-dir"))
    {
        check(!strcmp(c[3], "(unset)"), "resource tier");
        bit = RESOURCE;
    }
    else
    {
        check(n >= 8 && !strcmp(c[5], "-std=c17") &&
              !strcmp(c[6], v3 ? "-march=x86-64-v3" : "-march=x86-64-v4") &&
              !strcmp(c[7], "-maes"), "probe flags");
        unsigned k = 8;
        if (!v3)
        {
            for (unsigned i = 0; i < sizeof(vector_flags) / sizeof(vector_flags[0]); i += 1)
            {
                check(k < n && !strcmp(c[k], vector_flags[i]), "vector flags");
                k += 1;
            }
        }
        if (n == k + 3 && !strcmp(c[k], inc) && !strcmp(c[k + 1], "-fsyntax-only"))
        {
            const char* const host[] = { "zen5", "v3" };
            check(!strcmp(c[3], "(unset)"), "probe tier");
            for (unsigned i = 0; i < 2; i += 1)
            {
                char source[128];
                snprintf(source, sizeof(source), "%shost_isa_%s.c", dir, host[i]);
                if (!strcmp(c[k + 2], source))
                {
                    bit = i ? V3 : ZEN;
                }
            }
        }
        else
        {
            const char* const args[] = {
                "-fno-strict-aliasing", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function",
                "-Wno-pragma-once-outside-header", inc, "-fsyntax-only", "-MMD", "-MT", "deps", "-MF",
            };
            for (unsigned i = 0; i < sizeof(args) / sizeof(args[0]); i += 1)
            {
                check(k < n && !strcmp(c[k], args[i]), "isolation flags");
                k += 1;
            }
            check(k + 2 == n && !strcmp(c[3], row->tier), "isolation tier or paths");
            const char* const parts[] = { "verify", "interp", "soa" };
            for (unsigned i = 0; i < 3; i += 1)
            {
                char input[192];
                char dep[128];
                const char* prefix = moved ? "" : "c_wavefront_opt_";
                const char* folder = !moved ? "" : i == 1 ? "opt/x86_64/" : "opt/";
                snprintf(input, sizeof(input), "%s/src/buster/compiler/%s%sb2_%s.c", c[0], folder, prefix, parts[i]);
                snprintf(dep, sizeof(dep), "%s%sb2_%s.c.d", dir, prefix, parts[i]);
                if (!strcmp(c[k], dep) && !strcmp(c[k + 1], input))
                {
                    bit = VERIFY << i;
                }
            }
        }
    }
    check(bit, "probe input");
    return bit;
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
        if (!strcmp(r->name, "buster-cc"))
        {
            moved = true;
        }
        if (strcmp(c[1], "link"))
        {
            check(strlen(c[1]) == 64 && strlen(c[3]) == 64 && strlen(c[4]) == 64, r->name);
            strcpy(r->command, c[1]);
            strcpy(r->dependency, c[3]);
            r->count = number(c[2], BUSTER_FILES);
        }
    }
    check(fclose(table) == 0, "inputs close");
    table = open_table(rows[row].name, ".argv");
    const char* dir = !strcmp(rows[row].tier, "v3") && !strcmp(rows[row].arch, "vector") ?
                      "/dev/shm/wf_gates_v3/" : "/dev/shm/wf_gates/";
    const bool v3 = !strcmp(rows[row].tier, "v3");
    const bool secondary = v3 && !strcmp(rows[row].arch, "vector");
    const bool isolation = secondary || !strcmp(rows[row].name, "w2") || !strcmp(rows[row].name, "v3-2");
    const unsigned expected = ZEN | (v3 ? V3 : 0) | (secondary ? 0 : RESOURCE) |
                              (isolation ? VERIFY | INTERP | SOA : 0);
    unsigned seen = 0;
    while ((n = split(table, c, 256)))
    {
        check(n >= 6 && !strcmp(c[0], "/home/runner/work/buster/buster") &&
              !strcmp(c[1], rows[row].arch) && !strcmp(c[2], rows[row].sanitizer) &&
              !strcmp(c[4], "/home/runner/work/_temp/buster-hosted-tools/llvm-23.1.4/bin/clang"), "context");
        bool output = false;
        for (unsigned i = 5; i < n; ++i)
        {
            if (!strcmp(c[i], "-o"))
            {
                check(!output && i + 1 < n && !strncmp(c[i + 1], dir, strlen(dir)) && !strcmp(c[3], rows[row].tier), "output");
                output = true;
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
                else
                {
                    link_driver(r->name, dir, c, n, i);
                }
            }
        }
        if (!output)
        {
            const unsigned bit = side_command(&rows[row], dir, c, n);
            check(!(bit & seen), "repeated probe");
            seen |= bit;
        }
    }
    check(fclose(table) == 0, "arguments close");
    check(seen == expected, "probe inventory");
}

static void dependencies(void)
{
    FILE* table = open_table("files", "");
    char* c[3];
    bool referenced[BUSTER_FILES] = { false };
    unsigned n;
    while ((n = split(table, c, 2)))
    {
        check(n == 2 && file_count < BUSTER_FILES && strlen(c[0]) == 64 &&
              strspn(c[0], "0123456789abcdef") == 64 && *c[1] == '/', "file");
        check(!file_count || strcmp(files[file_count - 1] + 65, c[1]) < 0, "duplicate or unordered path");
        char* entry = files[file_count++];
        check(65 + strlen(c[1]) < sizeof(files[0]), "path");
        strcpy(entry, c[0]);
        strcpy(entry + 65, c[1]);
    }
    check(fclose(table) == 0, "dictionary close");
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
            const unsigned index = number(word, file_count) - 1;
            referenced[index] = true;
            const char* entry = files[index];
            field(entry + 65);
            field(entry);
            count += 1;
        }
        check(count == r->count, r->name);
        verify(r->dependency, r->name);
        r->saw_dependencies = true;
    }
    check(fclose(table) == 0, "dependencies close");
    for (unsigned i = 0; i < file_count; i += 1)
    {
        check(referenced[i], "unreferenced path");
    }
}

int main(int argc, char** argv)
{
    const bool pair = argc == 2 && !strcmp(argv[1], "--pair");
    check(argc == 1 || pair, "usage: verify [--pair]");
    bool selected[BUSTER_ROWS];
    for (unsigned row = 0; row < BUSTER_ROWS; row += 1)
    {
        selected[row] = !pair || !strcmp(rows[row].name, "second") || !strcmp(rows[row].name, "v3-2");
        if (selected[row])
        {
            commands(row);
        }
    }
    dependencies();
    puts("row\tcompiles\tlinks\tdependency_entries");
    for (unsigned row = 0; row < BUSTER_ROWS; row += 1)
    {
        if (!selected[row])
        {
            continue;
        }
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
