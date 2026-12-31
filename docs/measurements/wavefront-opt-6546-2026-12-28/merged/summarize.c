// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Aggregate each unit separately. A missing counter or an unsuccessful compile invalidates the run.
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* const metrics[] = {
    "wf_opt_record_file_decl_cold",
    "file_tokens",
    "wf_opt_record_struct_fields_cold",
    "wf_opt_parse_declarator",
    "wf_opt_parse_decl_spec",
    "wf_opt_parse_decl_spec_slow_cold",
    "wf_opt_parse_param_list_flat",
    "wf_opt_parse_attrs",
    "wf_opt_find_matching_rparen",
    "wf_opt_intern_type",
    "wf_opt_make_func",
    "wf_opt_capture_fn_cold",
    "wf_opt_resolve_ident_cold",
    "wf_opt_resolve_field_cold",
    "wf_opt_param_type",
    "wf_opt_project_cold",
    "wf_opt_parse_file_decl_tokens_cold",
    "wf_opt_materialize_all_pending_cold",
    "parsed_tokens",
    "queued",
    "queued_tokens",
    "replayed",
    "replayed_tokens",
    "empty_records",
    "name_log",
    "name_swaps",
    "tok_bytes",
    "fns",
    "deferred",
    "body_toks",
    "params",
    "types",
    "fn_sigs",
    "attrs",
    "fallback_fns",
    "fallback_refs",
    "total_bytes",
};

#define BUSTER_METRICS (sizeof(metrics) / sizeof(*metrics))

typedef struct Counts Counts;
struct Counts
{
    uint64_t values[BUSTER_METRICS];
    uint64_t insns;
};

static FILE* log_file(const char* root, const char* unit, const char* suffix)
{
    char path[4096];
    const int n = snprintf(path, sizeof(path), "%s/%s%s.log", root, unit, suffix);
    FILE* const file = n > 0 && n < (int)sizeof(path) ? fopen(path, "r") : NULL;
    if (file == NULL)
    {
        perror(path);
        exit(1);
    }
    return file;
}

static uint64_t instructions(const char* root, const char* unit, const char* suffix)
{
    FILE* const file = log_file(root, unit, suffix);
    uint64_t count = 0u;
    char extra = 0;
    if (fscanf(file, "%16" SCNx64 " %c", &count, &extra) != 1 || count == 0u || ferror(file) || fclose(file) != 0)
    {
        fprintf(stderr, "bad instruction log for %s in %s\n", unit, root);
        exit(1);
    }
    return count;
}

static void read_unit(Counts* row, Counts* total, const char* root, const char* insns, const char* unit)
{
    FILE* const file = log_file(root, unit, ".o");
    char* line = NULL;
    size_t available = 0u;
    unsigned seen[BUSTER_METRICS] = { 0 };
    while (getline(&line, &available, file) > 0)
    {
        if (strncmp(line, "visits ", 7u) == 0 || strncmp(line, "wf_opt_capture: ", 16u) == 0)
        {
            for (char* p = strtok(line, " \n"); p != NULL; p = strtok(NULL, " \n"))
            {
                const char* const eq = strchr(p, '=');
                if (eq != NULL)
                {
                    const size_t len = (size_t)(eq - p);
                    for (size_t i = 0u; i < BUSTER_METRICS; i += 1u)
                    {
                        if (len == strlen(metrics[i]) && memcmp(p, metrics[i], len) == 0)
                        {
                            char* end;
                            errno = 0;
                            row->values[i] = strtoull(eq + 1, &end, 10);
                            if (errno != 0 || end == eq + 1 || *end != '\0')
                            {
                                fprintf(stderr, "bad value %s in %s\n", p, unit);
                                exit(1);
                            }
                            seen[i] += 1u;
                        }
                    }
                }
            }
        }
    }
    free(line);
    if (ferror(file) || fclose(file) != 0)
    {
        exit(1);
    }
    for (size_t i = 0u; i < BUSTER_METRICS; i += 1u)
    {
        if (seen[i] != 1u)
        {
            fprintf(stderr, "found %u instances of %s for %s in %s\n", seen[i], metrics[i], unit, root);
            exit(1);
        }
        total->values[i] += row->values[i];
    }
    row->insns = instructions(insns, unit, ".o");
    total->insns += row->insns;
}

static void header(FILE* out)
{
    fputs("\tarm\tfresh_insns", out);
    for (size_t i = 0u; i < BUSTER_METRICS; i += 1u)
    {
        fprintf(out, "\t%s", metrics[i]);
    }
    fputc('\n', out);
}

static void write_counts(FILE* out, unsigned arm, const Counts* row)
{
    fprintf(out, "\t%s\t%" PRIu64, arm == 0u ? "base" : "head", row->insns);
    for (size_t i = 0u; i < BUSTER_METRICS; i += 1u)
    {
        fprintf(out, "\t%" PRIu64, row->values[i]);
    }
    fputc('\n', out);
}

static void finish_corpus(FILE* out, const char* name, unsigned count, const Counts* totals, char** argv)
{
    for (unsigned arm = 0u; arm < 2u; arm += 1u)
    {
        const uint64_t batch = instructions(argv[4u + arm * 3u], name, "");
        fprintf(out, "%s\t%u\t%" PRIu64, name, count, batch);
        write_counts(out, arm, &totals[arm]);
    }
}

int main(int argc, char** argv)
{
    const bool generated = argc == 9 && strcmp(argv[4], "-") == 0 && strcmp(argv[7], "-") == 0;
    if (argc != 9)
    {
        fprintf(stderr, "usage: summarize units visits0 ins0 batch0 visits1 ins1 batch1 totals.tsv > units.tsv\n");
        exit(2);
    }
    FILE* const file = fopen(argv[1], "r");
    FILE* const summary = fopen(argv[8], "w");
    if (file == NULL || summary == NULL)
    {
        perror("summarize");
        exit(2);
    }
    fputs("unit", stdout);
    header(stdout);
    fputs("corpus\tunits\tbatch_insns", summary);
    header(summary);
    char current[32] = { 0 };
    unsigned rows = 0u;
    unsigned units = 0u;
    unsigned corpora = 0u;
    Counts totals[2] = { 0 };
    char* line = NULL;
    size_t available = 0u;
    while (getline(&line, &available, file) > 0)
    {
        char* unit = strtok(line, "\t");
        char* sep = unit != NULL ? strrchr(unit, '-') : NULL;
        if (sep == NULL || (size_t)(sep - unit) >= sizeof(current))
        {
            exit(1);
        }
        *sep = '\0';
        if (strcmp(current, unit) != 0)
        {
            if (units > 0u && !generated)
            {
                finish_corpus(summary, current, units, totals, argv);
            }
            memcpy(current, unit, strlen(unit) + 1u);
            units = 0u;
            corpora += 1u;
            memset(totals, 0, sizeof(totals));
        }
        *sep = '-';
        if (strlen(sep + 1) != 4u || strspn(sep + 1, "0123456789") != 4u || (!generated && strtoul(sep + 1, NULL, 10) != units))
        {
            fprintf(stderr, "unit missing or out of order before %s\n", unit);
            exit(1);
        }
        for (unsigned arm = 0u; arm < 2u; arm += 1u)
        {
            Counts row = { 0 };
            read_unit(&row, totals + arm, argv[2u + arm * 3u], argv[3u + arm * 3u], unit);
            fputs(unit, stdout);
            write_counts(stdout, arm, &row);
        }
        rows += 1u;
        units += 1u;
    }
    if (units > 0u && !generated)
    {
        finish_corpus(summary, current, units, totals, argv);
    }
    free(line);
    const bool complete = generated ? rows == 35u && corpora == 7u : rows == 1594u && corpora == 8u;
    const bool success = complete && !ferror(file) && !ferror(summary) && !ferror(stdout);
    const bool closed = fclose(file) == 0 && fclose(summary) == 0 && fflush(stdout) == 0;
    return success && closed ? 0 : 1;
}
