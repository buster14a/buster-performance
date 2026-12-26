// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Summarize the coverage export and the final compiler state. Each count is a hook, never a timer.
#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* const names[] = {
    "wf_eval_expr",
    "wf_sink_walk_expr",
    "wf_bind_push",
    "wf_fs_phrase_run",
    "wf_declare_again_cold",
    "wf_materialize_fn_proto_cold",
    "wf_parse_decl_item_cold",
    "wf_eval_array_bound_cold",
    "wf_parse_struct_body_cold",
    "wf_materialize_struct_cold",
    "wf_parse_bitfield_cold",
    "wf_infer_expr_type_cold",
    "wf_eval_const_expr_named_cold",
    "wf_generic_pick_cold",
    "wf_type_conditional",
    "wf_expr_tern_reduce_cold",
    "wf_tern_pointer_type_cold",
    "wf_sink_sc_reduce_ternary_cold",
    "wf_eval_direct_call_hot",
    "wf_sink_eval_direct_call",
    "wf_eval_call_var_leaf_cold",
    "wf_b1_call_ind_sig_cold",
    "wf_call_count_check_cold",
    "wf_emit_switch_dispatch_cold",
    "wf_sink_close_switch_cold",
    "wf_arith",
    "wf_emit_assign_op",
    "wf_b1_store_to_lval",
    "wf_sink_try_fast_assign",
    "wf_b1_emit_member",
    "wf_type_compatible",
    "wf_type_promote",
    "wf_type_arithmetic",
    "wf_eval_sizeof_cold",
    "wf_b1d_expr_type_sizeof",
    "walk_expr:363",
    "walk_expr:476",
    "walk_expr:488",
    "walk_expr:529",
    "walk_expr:544",
    "lower:12155",
    "lower:14415",
    "walk_body:234",
    "wf_opt_codegen_check",
    "wf_opt_codegen_word_error",
    "wf_opt_codegen_append",
    "wf_b1_refuse",
    "wf_emit_call_full_cold",
    "wf_sink_eval_direct_call_slow_cold",
    "wf_b1_emit_call",
    "wf_eval_generic_cold",
    "wf_sink_eval_generic_cold",
    "wf_generic_const_pick_cold",
};

static void check(bool valid, const char* text)
{
    if (!valid)
    {
        fprintf(stderr, "profile: %s\n", text);
        exit(2);
    }
}

static FILE* open_log(const char* root, const char* driver, const char* unit, const char* file)
{
    char path[2048];
    const int z = snprintf(path, sizeof(path), "%s/%s-%s/%s", root, driver, unit, file);
    check(z > 0 && (size_t)z < sizeof(path), "long path");
    FILE* f = fopen(path, "r");
    check(f != NULL, path);
    return f;
}

static void finish(FILE* f)
{
    check(!ferror(f) && fclose(f) == 0, "input");
}

static void tally(FILE* f)
{
    enum { count = sizeof(names) / sizeof(*names) };
    bool seen[count] = { false };
    uint64_t visits[count] = { 0 };
    char line[2048];
    const char* file = NULL;
    while (fgets(line, sizeof(line), f) != NULL)
    {
        char key[128] = { 0 };
        uint64_t value = 0;
        if (strncmp(line, "SF:", 3) == 0)
        {
            file = strstr(line, "/c_wavefront_walk_expr.c") != NULL ? "walk_expr" :
                   strstr(line, "/c_wavefront_walk_body.c") != NULL ? "walk_body" :
                   strstr(line, "/c_wavefront_lower.c") != NULL ? "lower" : NULL;
        }
        else if (strncmp(line, "FNDA:", 5) == 0)
        {
            check(sscanf(line + 5, "%" SCNu64 ",%*[^:]:%127s", &value, key) == 2, "FNDA");
        }
        else if (file != NULL && strncmp(line, "DA:", 3) == 0)
        {
            unsigned n = 0;
            check(sscanf(line + 3, "%u,%" SCNu64, &n, &value) == 2, "DA");
            snprintf(key, sizeof(key), "%s:%u", file, n);
        }
        if (key[0] != 0)
        {
            for (unsigned j = 0; j < count; ++j)
            {
                if (strcmp(key, names[j]) == 0)
                {
                    check(!seen[j], key);
                    seen[j] = true;
                    visits[j] = value;
                }
            }
        }
    }
    for (unsigned j = 0; j < count; ++j)
    {
        if (seen[j])
        {
            printf("\t%" PRIu64, visits[j]);
        }
        else
        {
            printf("\t-");
        }
    }
    putchar('\n');
    finish(f);
}

static void objects(FILE* f, const char* unit)
{
    char line[2048], name[64], hash[32];
    unsigned n = 0;
    check(fgets(line, sizeof(line), f) != NULL && sscanf(line, "INPUT %63s %31s %u", name, hash, &n) == 3 &&
              strcmp(name, unit) == 0, "input header");
    printf("\t%s\t%u", hash, n);
    unsigned rows = 0;
    uint64_t totals[13] = { 0 };
    while (fgets(line, sizeof(line), f) != NULL)
    {
        char* rest = NULL;
        char* word = strtok_r(line, "\t\n", &rest);
        check(word != NULL && strcmp(word, "END") == 0 && strtok_r(NULL, "\t\n", &rest) != NULL, "unit");
        for (unsigned i = 0; i < 13; ++i)
        {
            word = strtok_r(NULL, "\t\n", &rest);
            check(word != NULL && strspn(word, "0123456789") == strlen(word), "held count");
            totals[i] += strtoull(word, NULL, 10);
        }
        check(strtok_r(NULL, "\t\n", &rest) == NULL, "extra counts");
        ++rows;
    }
    check(n == rows, "missing unit");
    for (unsigned i = 0; i < 13; ++i)
    {
        printf("\t%" PRIu64, totals[i]);
    }
    finish(f);
}

static void census(FILE* f)
{
    char line[2048];
    uint64_t body = 0;
    uint64_t all = 0;
    while (fgets(line, sizeof(line), f) != NULL && body == 0)
    {
        char* at = strstr(line, "\"toks_expanded\": ");
        char* in = strstr(line, "\"toks_func_body\": ");
        if (at != NULL && in != NULL)
        {
            all = strtoull(strchr(at, ':') + 1, NULL, 10);
            body = strtoull(strchr(in, ':') + 1, NULL, 10);
        }
    }
    check(body > 0 && all >= body, "token counts");
    printf("\t%" PRIu64 "\t%" PRIu64, all, body);
    finish(f);
}

int main(int argc, char** argv)
{
    check(argc >= 2, "profile PROBE_ROOT [ID ...]");
    const bool focused = argc > 2;
    const char* const corpora[] = { "sqlite3", "shell", "lua33", "musl1336", "ctest220", "raddbg", "radbin", "lnk" };
    printf("%s", focused ? "driver\tid" :
               "driver\tcorpus\thash\tunits\theld\theld_tokens\tunemitted\tunemitted_tokens\tunemitted_pre\tstruct_count"
               "\tlazy_records\tlazy_tokens\tlazy_pre\tlazy_proto_count\tredeclared_count\ttype_row_count\tfn_sig_count"
               "\texpanded_0C\tbody_0C");
    for (unsigned i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        printf("\t%s", names[i]);
    }
    putchar('\n');
    for (unsigned i = 0; i < 2; ++i)
    {
        const char* driver = i == 0 ? "wf_cc" : "wf_opt_cc";
        if (focused)
        {
            for (int j = 2; j < argc; ++j)
            {
                char path[2048];
                const int z = snprintf(path, sizeof(path), "%s/%s-%s.lcov", argv[1], driver, argv[j]);
                check(z > 0 && (size_t)z < sizeof(path), "long path");
                FILE* f = fopen(path, "r");
                check(f != NULL, path);
                printf("%s\t%s", driver, argv[j]);
                tally(f);
            }
            continue;
        }
        for (unsigned j = 0; j < sizeof(corpora) / sizeof(*corpora); ++j)
        {
            const char* unit = corpora[j];
            FILE* diff = open_log(argv[1], driver, unit, "diff.log");
            check(fgetc(diff) == EOF, "different output trees");
            finish(diff);
            printf("%s\t%s", driver, unit);
            objects(open_log(argv[1], driver, unit, "counted.log"), unit);
            census(open_log(argv[1], "wf_cc", unit, "census.json"));
            tally(open_log(argv[1], driver, unit, "lcov"));
        }
    }
    return fflush(stdout) == 0 && !ferror(stdout) ? EXIT_SUCCESS : EXIT_FAILURE;
}
