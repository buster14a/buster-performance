// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Empirical delta per corpus. No inference about a new platform, compiler, or future mix.
typedef struct
{
    char name[16];
    double mean, ab, ba;
} Charge;

static Charge charges[8];

static void read_profile(const char* path)
{
    FILE* f = fopen(path, "r");
    char line[512];
    check(f && fgets(line, sizeof(line), f));
    for (unsigned i = 0; i < 8; i++)
    {
        Charge* r = charges + i;
        check(fgets(line, sizeof(line), f) && sscanf(line, "%15s %lf %lf %lf", r->name, &r->mean, &r->ab, &r->ba) == 4);
        check(r->mean >= 0 && r->ab > 0 && r->ba > 0 && 2 * r->mean == r->ab + r->ba);
    }
    check(fgetc(f) == EOF && !ferror(f) && !fclose(f));
}

static Charge saving(const char* name)
{
    const char* corpus = strchr(name, '-');
    check(corpus != NULL);
    corpus++;
    const size_t length = strcspn(corpus, "-");
    check(!corpus[length] || !strcmp(corpus + length, "-again"));
    unsigned i = 0;
    while (i < 8 && (strlen(charges[i].name) != length || strncmp(corpus, charges[i].name, length)))
    {
        i++;
    }
    check(i < 8);
    return charges[i];
}
