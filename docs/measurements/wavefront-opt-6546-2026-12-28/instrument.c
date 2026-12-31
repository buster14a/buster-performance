// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Apply to a disposable copy of opt/capture.c on stdin. The driver reports once per input.
// The compared stock builds contain none of this code.
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static const char* const names[] = {
    "wf_opt_record_file_decl_cold",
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
};

#define COUNTERS (sizeof(names) / sizeof(*names))

int main(void)
{
    char line[4096];
    size_t pending = COUNTERS;
    bool report = false;
    bool reported = false;
    bool ok = true;
    bool matched[COUNTERS] = { false };
    printf("static unsigned long long visits[%zu];\n", COUNTERS + 1u);
    while (ok && fgets(line, sizeof(line), stdin) != NULL)
    {
        if (strncmp(line, "static ", 7u) == 0 && strstr(line, ");") == NULL)
        {
            for (size_t i = 0u; i < COUNTERS; i += 1u)
            {
                const char* start = strstr(line, names[i]);
                if (start != NULL && start[strlen(names[i])] == '(')
                {
                    pending = i;
                }
            }
            report = strstr(line, "wf_opt_report_stats_cold(") != NULL;
        }
        fputs(line, stdout);
        if (line[0] == '{' && pending < COUNTERS)
        {
            if (matched[pending])
            {
                fprintf(stderr, "duplicate site for %s\n", names[pending]);
                ok = false;
            }
            matched[pending] = true;
            printf("    visits[%zu] += 1u;\n", pending);
            if (pending == 0u)
            {
                printf("    visits[%zu] += decl_end - decl_start;\n", COUNTERS);
            }
            pending = COUNTERS;
        }
        if (line[0] == '{' && report)
        {
            fputs("    fprintf(out, \"visits", stdout);
            for (size_t i = 0u; i < COUNTERS; i += 1u)
            {
                printf(" %s=%%llu", names[i]);
            }
            fputs(" file_tokens=%llu\\n\"", stdout);
            for (size_t i = 0u; i <= COUNTERS; i += 1u)
            {
                printf(", visits[%zu]", i);
            }
            fputs(");\n", stdout);
            reported = true;
            report = false;
        }
    }
    for (size_t i = 0u; i < COUNTERS; i += 1u)
    {
        fprintf(stderr, "%s %s\n", names[i], matched[i] ? "instrumented" : "absent");
    }
    return !ok || !reported || !matched[8] || !matched[10] || ferror(stdin) || ferror(stdout);
}
