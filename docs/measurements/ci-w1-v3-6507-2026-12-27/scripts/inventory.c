// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compare local inputs.c manifests. This does not read or certify Actions jobs.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    VECTOR,
    SECOND,
    HOST1,
    HOST2,
    HOST3,
    HOST4,
    W2,
    M1,
    T1,
    SHADOW,
    ROWS
};
#define BUSTER_SLOTS 27
#define BUSTER_LINKS 3

typedef struct Target Target;
struct Target
{
    const char* before;
    const char* after;
    // w1 vector, w1 v3, v3-1..4 and rehearsal. The three remaining
    // vector rows have the same slots as their v3 partners.
    const char* presence;
};

static const Target targets[] = {
    { "buster-wf", NULL, "1110001" },
    { "wf_cc.o", NULL, "1110111" },
    { "buster-wf-san", NULL, "0101000" },
    { "buster-ld", NULL, "1000000" },
    { "buster-wf-msan", NULL, "0000100" },
    { "buster-wf-tsan", NULL, "0000010" },
    { "wf_opt_cc.o", NULL, "1110111" },
    { "wf_opt_test", NULL, "0101000" },
    { "wf_opt_test_san", NULL, "0101000" },
    { "wf_opt_enc_test", NULL, "0101000" },
    { "wf_opt_enc_test_san", NULL, "0101000" },
    { "wf_opt_b1_test", NULL, "0101000" },
    { "wf_opt_b1_test_san", NULL, "0101000" },
    { "wf_opt_b2_test", NULL, "0101000" },
    { "wf_opt_b2_test_san", NULL, "0101000" },
    { "wf_opt_corpus_test", NULL, "1111000" },
    { "wf_opt_corpus_test_san", NULL, "0101000" },
    { "wf_objcheck", NULL, "1110011" },
    { "wf_cxx.o", NULL, "1110001" },
    { "buster-wf-cxx-san", "buster-cxx-san", "1110001" },
    { "wf_cxx_check", NULL, "1110001" },
    { "wf_equiv", NULL, "0100101" },
    { "buster-wf-opt-san", "buster-opt-san", "0101000" },
    { "wf_number_test", NULL, "0100011" },
    { "wf_number_test_ubsan", NULL, "0100011" },
    { "wf_cc_other.o", NULL, "0100011" },
    { "wf_opt_cc_other.o", NULL, "0100011" },
    { "buster-wf-cc", "buster-cc", "1110111" },
    { "buster-wf-opt", "buster-opt", "1110111" },
    { "buster-wf-cxx", "buster-cxx", "1110001" },
};
#define BUSTER_COUNT (sizeof(targets) / sizeof(targets[0]))
_Static_assert(BUSTER_COUNT == BUSTER_SLOTS + BUSTER_LINKS, "unexpected targets");

static const char* const rows[ROWS] = { "w1", "second", "v3-1", "v3-2", "v3-3", "v3-4", "w2", "m1", "t1", "shadow" };
static char records[ROWS][BUSTER_COUNT][512];

static void require(bool ok, const char* what, const char* where)
{
    if (!ok)
    {
        fprintf(stderr, "inventory refused %s in %s\n", what, where);
        exit(1);
    }
}

static const char* name(size_t i, bool moved)
{
    return moved && targets[i].after ? targets[i].after : targets[i].before;
}

static bool hex(const char* field)
{
    return strlen(field) == 64 && strspn(field, "0123456789abcdef") == 64;
}

static bool wanted(size_t row, size_t i)
{
    const size_t column[ROWS] = { 0, 1, 2, 3, 4, 5, 3, 4, 5, 6 };
    return targets[i].presence[column[row]] == '1';
}

static void read_row(size_t row, bool moved)
{
    char path[80];
    snprintf(path, sizeof(path), "%s.inputs.tsv", rows[row]);
    FILE* file = fopen(path, "r");
    require(file != NULL, "missing manifest", path);
    char text[512];
    while (fgets(text, sizeof(text), file))
    {
        char original[sizeof(text)];
        strcpy(original, text);
        char* fields[6];
        size_t count = 0;
        for (char* word = strtok(text, "\t\n"); word != NULL; word = strtok(NULL, "\t\n"))
        {
            require(count < 6, "extra column", path);
            fields[count++] = word;
        }
        require(count == 6 && strchr(original, '\n') && !strstr(original, "\t\t") &&
                !strstr(original, "\t\n") && *original != '\t', "short or blank field", path);
        size_t i = 0;
        while (i < BUSTER_COUNT && strcmp(fields[0], name(i, moved)))
        {
            i += 1;
        }
        require(i < BUSTER_COUNT && wanted(row, i) && !records[row][i][0], fields[0], path);
        require(hex(fields[5]), "missing binary digest", fields[0]);
        if (i < BUSTER_SLOTS)
        {
            require(hex(fields[1]) && hex(fields[3]) && hex(fields[4]) &&
                    fields[2][0] != '0' && strspn(fields[2], "0123456789") == strlen(fields[2]),
                    "invalid input digest or count", fields[0]);
        }
        else
        {
            require(!strcmp(fields[1], "link") && !strcmp(fields[2], "0") &&
                    !strcmp(fields[3], "-") && !strcmp(fields[4], "-"), "invalid link", fields[0]);
        }
        strcpy(records[row][i], original);
    }
    require(!ferror(file) && !fclose(file), "read failure", path);
    for (size_t i = 0; i < BUSTER_COUNT; i += 1)
    {
        require(wanted(row, i) == (records[row][i][0] != 0), name(i, moved), path);
    }
}

int main(int argc, char** argv)
{
    require(argc == 3 && (!strcmp(argv[1], "pre") || !strcmp(argv[1], "post")) &&
            (!strcmp(argv[2], "pair") || !strcmp(argv[2], "baseline") || !strcmp(argv[2], "all")),
            "usage", "inventory pre|post pair|baseline|all");
    const bool moved = !strcmp(argv[1], "post");
    const bool pair = !strcmp(argv[2], "pair");
    const bool baseline = !strcmp(argv[2], "baseline");
    const size_t end = baseline ? SHADOW : ROWS;
    for (size_t r = 0; r < end; r += 1)
    {
        if (!pair || r == SECOND || r == HOST2)
        {
            read_row(r, moved);
        }
    }
    for (size_t i = 0; i < BUSTER_COUNT; i += 1)
    {
        // Compare overlaps within each tier. Never merge across tiers.
        const char* reference[2] = { NULL, NULL };
        for (size_t r = 0; r < end; r += 1)
        {
            if ((!pair || r == SECOND || r == HOST2) && wanted(r, i))
            {
                const bool vector = r == VECTOR || r == W2 || r == M1 || r == T1;
                if (reference[vector])
                {
                    require(!strcmp(reference[vector], records[r][i]), name(i, moved), rows[r]);
                }
                reference[vector] = records[r][i];
            }
        }
        require((wanted(HOST2, i) + wanted(SHADOW, i)) == wanted(SECOND, i), "ownership", name(i, moved));
    }
    if (pair)
    {
        puts("12/12 v3-2 inputs and outputs equal the secondary build");
    }
    else
    {
        printf("slot\toutput\tw1-vector\tw1-v3\tv3-1\tv3-2\tv3-3\tv3-4\tw2\tm1\tt1");
        puts(baseline ? "" : "\tw1-v3-proposed\tw1-v3-owner");
        for (size_t i = 0; i < BUSTER_COUNT; i += 1)
        {
            if (i < BUSTER_SLOTS)
            {
                printf("%zu", i);
            }
            else
            {
                printf("link");
            }
            printf("\t%s", name(i, moved));
            for (size_t r = 0; r < end; r += 1)
            {
                printf("\t%d", records[r][i][0] != 0);
            }
            if (!baseline)
            {
                printf("\t%s", wanted(HOST2, i) ? "v3-2" : wanted(SHADOW, i) ? "w1" : "-");
            }
            putchar('\n');
        }
    }
    return ferror(stdout) || fflush(stdout) != 0;
}
