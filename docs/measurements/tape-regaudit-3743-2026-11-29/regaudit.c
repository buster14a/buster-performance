// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// regaudit: the tape path compiled with BUSTER_TAPE_DEBUG_REGISTERS, run over a list of units (#3743). Each unit is
// compiled as `-c` with the request the driver builds from --predefines, -isystem, -I and -D, for PIC and without;
// the generator's register checks report on stderr, and the totals close the run.
//
//   regaudit [--predefines FILE] [-isystem DIR]... [-IDIR]... [-DNAME[=VALUE]]... [--features FILE] [--no-pic-only]
//            [--pic-only] [-o OUTPUT] [--list FILE] [--test-tape] [INPUT...]
//
// FEATURES names a table of "QUERY NAME VALUE" lines, the driver's answers to __has_builtin and its kin; a query it
// lacks is answered 0.

#define _GNU_SOURCE
#ifndef REGAUDIT_PLAIN
#define BUSTER_TAPE_DEBUG_REGISTERS 1
#endif

#include "buster/compiler/c_tape.c"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct AuditFeature AuditFeature;
struct AuditFeature
{
    uint32_t query;
    uint32_t value;
    char name[64];
};

static AuditFeature audit_features[1024];
static uint32_t audit_feature_count;

static uint32_t audit_feature_query(void* context, uint32_t query, const uint8_t* name, uint32_t length)
{
    (void)context;
    uint32_t value = 0;
    bool found = false;
    for (uint32_t i = 0; i < audit_feature_count && !found; i += 1)
    {
        if (audit_features[i].query == query && strlen(audit_features[i].name) == length && memcmp(audit_features[i].name, name, length) == 0)
        {
            value = audit_features[i].value;
            found = true;
        }
    }
    return value;
}

static void audit_features_read(const char* path)
{
    FILE* const file = fopen(path, "r");
    if (file != NULL)
    {
        while (audit_feature_count < 1024u && fscanf(file, "%u %63s %u", &audit_features[audit_feature_count].query, audit_features[audit_feature_count].name, &audit_features[audit_feature_count].value) == 3)
        {
            audit_feature_count += 1;
        }
        fclose(file);
    }
}

int main(int argc, char** argv)
{
    static const char* directories[64];
    static uint8_t system_flags[64];
    static const char* macros[256];
    static const char* inputs[65536];
    uint32_t directory_count = 0;
    uint32_t macro_count = 0;
    uint32_t input_count = 0;
    const char* predefines = NULL;
    const char* output = "/dev/null";
    bool pic_runs[2] = { true, true };
    bool test_tape = false;
    // -I directories first, then -isystem, as the driver orders the search.
    for (int pass = 0; pass < 2; pass += 1)
    {
        for (int i = 1; i < argc; i += 1)
        {
            const char* const a = argv[i];
            if (strncmp(a, "-I", 2) == 0)
            {
                if (pass == 0 && directory_count < 64u)
                {
                    directories[directory_count] = a + 2;
                    system_flags[directory_count] = 0;
                    directory_count += 1;
                }
            }
            else if (strcmp(a, "-isystem") == 0 && i + 1 < argc)
            {
                if (pass == 1 && directory_count < 64u)
                {
                    directories[directory_count] = argv[i + 1];
                    system_flags[directory_count] = 1;
                    directory_count += 1;
                }
                i += 1;
            }
            else if (pass == 1)
            {
            }
            else if (strncmp(a, "-D", 2) == 0 && macro_count < 256u)
            {
                char* const macro = malloc(strlen(a) + 1u);
                macro[0] = 'D';
                strcpy(macro + 1, a + 2);
                macros[macro_count] = macro;
                macro_count += 1;
            }
            else if (strcmp(a, "--predefines") == 0 && i + 1 < argc)
            {
                predefines = argv[i + 1];
                i += 1;
            }
            else if (strcmp(a, "--features") == 0 && i + 1 < argc)
            {
                audit_features_read(argv[i + 1]);
                i += 1;
            }
            else if (strcmp(a, "-o") == 0 && i + 1 < argc)
            {
                output = argv[i + 1];
                i += 1;
            }
            else if (strcmp(a, "--no-pic-only") == 0)
            {
                pic_runs[1] = false;
            }
            else if (strcmp(a, "--pic-only") == 0)
            {
                pic_runs[0] = false;
            }
            else if (strcmp(a, "--test-tape") == 0)
            {
                test_tape = true;
            }
            else if (strcmp(a, "--list") == 0 && i + 1 < argc)
            {
                FILE* const list = fopen(argv[i + 1], "r");
                char line[4096];
                while (list != NULL && fgets(line, sizeof(line), list) != NULL && input_count < 65536u)
                {
                    line[strcspn(line, "\n")] = '\0';
                    if (line[0] != '\0')
                    {
                        inputs[input_count] = strdup(line);
                        input_count += 1;
                    }
                }
                if (list != NULL)
                {
                    fclose(list);
                }
                i += 1;
            }
            else if (a[0] != '-' && input_count < 65536u)
            {
                inputs[input_count] = a;
                input_count += 1;
            }
        }
    }
    int status = 0;
#ifdef BUSTER_TAPE_DEBUG_REGISTERS
    tape_debug_reg_reset = getenv("REGAUDIT_NO_RESET") == NULL;
#endif
    if (test_tape)
    {
#ifdef BUSTER_TAPE_DEBUG_REGISTERS
        tape_debug_reg_unit = "test-tape";
#endif
        char* tape_argv[] = { argv[0], NULL };
        status = run_c_tape_tests(1, tape_argv);
        fprintf(stderr, "regaudit: test-tape status %d\n", status);
    }
    uint32_t compiled = 0;
    uint32_t bailed = 0;
    uint32_t failed = 0;
    for (uint32_t u = 0; u < input_count; u += 1)
    {
        for (uint32_t p = 0; p < 2u; p += 1)
        {
            if (pic_runs[p])
            {
                const char* bail = NULL;
#ifdef BUSTER_TAPE_DEBUG_REGISTERS
                tape_debug_reg_unit = inputs[u];
#endif
                const CDirectRequest request = {
                    .input_path = inputs[u],
                    .output_path = output,
                    .predefines_path = predefines,
                    .directories = directories,
                    .directory_system = system_flags,
                    .directory_count = directory_count,
                    .macros = macros,
                    .macro_count = macro_count,
                    .pic = p == 1u,
                    .unwind_tables = true,
                    .release = true,
                    .out_bail_reason = &bail,
                    .feature_query = audit_feature_query,
                };
                const int result = c_tape_try_compile(&request);
                if (result == 0)
                {
                    compiled += 1;
                }
                else if (result == 1)
                {
                    bailed += 1;
                    if (getenv("REGAUDIT_BAILS") != NULL)
                    {
                        fprintf(stderr, "regaudit: bail: %s: %s\n", inputs[u], bail != NULL ? bail : "?");
                    }
                }
                else
                {
                    failed += 1;
                }
            }
        }
    }
    fprintf(stderr, "regaudit: %u units, %u objects written, %u bailed, %u failed\n", input_count, compiled, bailed, failed);
    uint64_t findings = 0;
#ifdef BUSTER_TAPE_DEBUG_REGISTERS
    for (uint32_t k = 0; k < TAPE_DEBUG_REG_KINDS; k += 1)
    {
        fprintf(stderr, "regaudit: %-28s %llu\n", tape_debug_reg_names[k], (unsigned long long)tape_debug_reg_counts[k]);
        findings += tape_debug_reg_counts[k];
    }
#endif
    return status != 0 || failed != 0 ? 2 : (findings != 0 ? 1 : 0);
}
