// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Moonshot B Sub-Census 1B (#5265): C validation harness comparing --wf-directives-only against
// clang -std=c17 -E (and stock buster-wf-cc) on #5293, #5308/#5312, #5303, and #5317 edge cases.
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct EdgeCase
{
    const char* name;
    const char* issue;
    const char* src;
    bool expect_good;
    bool expect_bad;
    uint32_t expect_cnt_if;
    uint32_t expect_pragma_bare;
    uint32_t expect_pragma_mac;
} EdgeCase;

static const EdgeCase g_cases[] = {
    {
        "5293_def_splice", "#5293",
        "#if 0\n#define X 1 \\\n#endif\nint BAD;\n#endif\nint GOOD;\n",
        true, false, 0, 0, 0
    },
    {
        "5293_code_splice", "#5293",
        "#if 0\nint x; \\\n#endif\nint BAD;\n#endif\nint GOOD;\n",
        true, false, 0, 0, 0
    },
    {
        "5293_linecmt_splice", "#5293",
        "#if 0\n// cmt \\\n#endif\nint BAD;\n#endif\nint GOOD;\n",
        true, false, 0, 0, 0
    },
    {
        "5293_ws_pos", "#5293",
        "#if 0\n   \\\n  #endif\nint GOOD;\n",
        true, false, 0, 0, 0
    },
    {
        "5293_ws_crlf_pos", "#5293",
        "#if 0\r\n   \\\r\n  #endif\r\nint GOOD;\r\n",
        true, false, 0, 0, 0
    },
    {
        "5293_bc_pos", "#5293",
        "#if 0\n/* c */ \\\n#endif\nint GOOD;\n",
        true, false, 0, 0, 0
    },
    {
        "5293_bc_quote_pos", "#5293",
        "#if 0\n/* \" */ \\\n#endif\nint GOOD;\n",
        true, false, 0, 0, 0
    },
    {
        "5293_active_code_splice", "#5293",
        "int x; \\\n#define BAD_M 1\n#ifdef BAD_M\nint BAD;\n#else\nint GOOD;\n#endif\n",
        true, false, 0, 0, 0
    },
    {
        "5308_endif_split", "#5308/#5312",
        "#if 0\n#endi\\\nf\nint GOOD;\n",
        true, false, 0, 0, 0
    },
    {
        "5308_endif_split_crlf", "#5308/#5312",
        "#if 0\r\n#endi\\\r\nf\r\nint GOOD;\r\n",
        true, false, 0, 0, 0
    },
    {
        "5308_hash_splice_endif", "#5308/#5312",
        "#if 0\n#\\\nendif\nint GOOD;\n",
        true, false, 0, 0, 0
    },
    {
        "5312_double_splice_endif", "#5308/#5312",
        "#if 0\n#\\\n\\\nendif\nint GOOD;\n",
        true, false, 0, 0, 0
    },
    {
        "5308_else_split", "#5308/#5312",
        "#if 0\nint BAD;\n#el\\\nse\nint GOOD;\n#endif\n",
        true, false, 0, 0, 0
    },
    {
        "5308_elif_split", "#5308/#5312",
        "#if 0\nint BAD;\n#e\\\nlif 1\nint GOOD;\n#endif\n",
        true, false, 0, 0, 0
    },
    {
        "5308_nested_split", "#5308/#5312",
        "#if 0\n#if 1\n#endi\\\nf\nint BAD;\n#endif\nint GOOD;\n",
        true, false, 0, 0, 0
    },
    {
        "5308_active_def_split", "#5308/#5312",
        "#def\\\nine SPLIT_OK 1\n#if SPLIT_OK\nint GOOD;\n#else\nint BAD;\n#endif\n",
        true, false, 0, 0, 0
    },
    {
        "5303_digraph_endif", "#5303",
        "#if 0\nint BAD;\n%:endif\nint GOOD;\n",
        true, false, 0, 0, 0
    },
    {
        "5303_digraph_else", "#5303",
        "#if 0\nint BAD;\n%: else\nint GOOD;\n%:endif\n",
        true, false, 0, 0, 0
    },
    {
        "5303_digraph_ws_splice", "#5303",
        "#if 0\n  \\\n%:endif\nint GOOD;\n",
        true, false, 0, 0, 0
    },
    {
        "5303_digraph_in_str_cmt", "#5303",
        "#if 0\nconst char *s = \"%:endif\";\n/* %:endif */\nint BAD;\n#endif\nint GOOD;\n",
        true, false, 0, 0, 0
    },
    {
        "5303_pragma_bare_and_mac", "#5303",
        "#define P _Pragma(\"pack(push, 1)\")\n_Pragma(\"pack(pop)\")\nint GOOD;\n",
        true, false, 0, 1, 1
    },
    {
        "5317_counter_enum_if", "#5317",
        "enum { a = __COUNTER__ };\n#if __COUNTER__ == 1\nint GOOD;\n#else\nint BAD;\n#endif\n",
        true, false, 1, 0, 0
    },
    {
        "5317_counter_macro_if", "#5317",
        "#define NEXT_ID __COUNTER__\nenum { a = NEXT_ID };\n#if __COUNTER__ == 1\nint GOOD;\n#else\nint BAD;\n#endif\n",
        true, false, 1, 0, 0
    },
    {
        "5317_counter_elif", "#5317",
        "enum { a = __COUNTER__, b = __COUNTER__ };\n#if 0\nint BAD;\n#elif __COUNTER__ == 2\nint GOOD;\n#else\nint BAD;\n#endif\n",
        true, false, 1, 0, 0
    },
};

static char* slurp(const char* path, size_t* out_len)
{
    FILE* f = fopen(path, "rb");
    if (f == NULL) { *out_len = 0; return NULL; }
    (void)fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    if (sz < 0) sz = 0;
    (void)fseek(f, 0, SEEK_SET);
    char* buf = (char*)malloc((size_t)sz + 1u);
    if (buf != NULL)
    {
        size_t n = fread(buf, 1u, (size_t)sz, f);
        buf[n] = '\0';
        *out_len = n;
    }
    fclose(f);
    return buf;
}

static bool has_decl_tok(const char* txt, const char* sym)
{
    const size_t sl = strlen(sym);
    const char* p = txt;
    bool found = false;
    while (p != NULL && !found)
    {
        p = strstr(p, sym);
        if (p == NULL) break;
        const bool left_ok = (p == txt) || !((p[-1] >= 'A' && p[-1] <= 'Z') || (p[-1] >= 'a' && p[-1] <= 'z') ||
                                             (p[-1] >= '0' && p[-1] <= '9') || p[-1] == '_');
        const char rc = p[sl];
        const bool right_ok = !((rc >= 'A' && rc <= 'Z') || (rc >= 'a' && rc <= 'z') ||
                                (rc >= '0' && rc <= '9') || rc == '_');
        if (left_ok && right_ok) found = true;
        else p += 1;
    }
    return found;
}

static uint32_t parse_u32_field(const char* s, const char* key)
{
    const char* p = strstr(s, key);
    return p != NULL ? (uint32_t)strtoul(p + strlen(key), NULL, 10) : 0u;
}

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: %s <clang_bin> <dir_only_cc> <work_dir>\n", argv[0]);
        return 2;
    }
    const char* clang_bin = argv[1];
    const char* dir_cc = argv[2];
    const char* wdir = argv[3];
    (void)mkdir(wdir, 0755);

    const size_t ncases = sizeof(g_cases) / sizeof(g_cases[0]);
    uint32_t passed = 0u;
    printf("case\tissue\tclang_good\tclang_bad\tdir1b_good\tdir1b_bad\tbarriers(cnt/pb/pm)\tmatch\n");
    for (size_t i = 0u; i < ncases; i += 1u)
    {
        const EdgeCase* c = &g_cases[i];
        char f_c[512], f_cl[512], f_d1[512], f_st[512], cmd[2048];
        snprintf(f_c, sizeof(f_c), "%s/%s.c", wdir, c->name);
        snprintf(f_cl, sizeof(f_cl), "%s/%s.clang.i", wdir, c->name);
        snprintf(f_d1, sizeof(f_d1), "%s/%s.dir1b.i", wdir, c->name);
        snprintf(f_st, sizeof(f_st), "%s/%s.dir1b.stats", wdir, c->name);

        FILE* fc = fopen(f_c, "wb");
        if (fc == NULL) return 1;
        fwrite(c->src, 1u, strlen(c->src), fc);
        fclose(fc);

        snprintf(cmd, sizeof(cmd), "'%s' -std=c17 -E -P '%s' > '%s' 2>/dev/null", clang_bin, f_c, f_cl);
        int rc_cl = system(cmd);
        snprintf(cmd, sizeof(cmd), "'%s' --wf-directives-only --wf-dir-dump-active --wf-dir-stats -c '%s' > '%s' 2> '%s'",
                 dir_cc, f_c, f_d1, f_st);
        int rc_d1 = system(cmd);

        size_t l_cl = 0, l_d1 = 0, l_st = 0;
        char* s_cl = slurp(f_cl, &l_cl);
        char* s_d1 = slurp(f_d1, &l_d1);
        char* s_st = slurp(f_st, &l_st);

        const bool cl_good = (rc_cl == 0 && s_cl != NULL) && has_decl_tok(s_cl, "GOOD");
        const bool cl_bad = (rc_cl == 0 && s_cl != NULL) && has_decl_tok(s_cl, "BAD");
        const bool d1_good = (rc_d1 == 0 && s_d1 != NULL) && has_decl_tok(s_d1, "GOOD");
        const bool d1_bad = (rc_d1 == 0 && s_d1 != NULL) && has_decl_tok(s_d1, "BAD");

        const uint32_t b_cnt = s_st != NULL ? parse_u32_field(s_st, "cnt_if=") : 0u;
        const uint32_t b_pb = s_st != NULL ? parse_u32_field(s_st, "pragma_bare=") : 0u;
        const uint32_t b_pm = s_st != NULL ? parse_u32_field(s_st, "pragma_mac=") : 0u;

        const bool ok = (rc_cl == 0 && rc_d1 == 0 &&
                         cl_good == c->expect_good && cl_bad == c->expect_bad &&
                         d1_good == cl_good && d1_bad == cl_bad &&
                         b_cnt == c->expect_cnt_if &&
                         b_pb == c->expect_pragma_bare &&
                         b_pm == c->expect_pragma_mac);
        if (ok) passed += 1u;
        printf("%-26s\t%-11s\t%u\t\t%u\t\t%u\t\t%u\t\t%u/%u/%u\t\t\t%s\n",
               c->name, c->issue, cl_good ? 1u : 0u, cl_bad ? 1u : 0u,
               d1_good ? 1u : 0u, d1_bad ? 1u : 0u, b_cnt, b_pb, b_pm, ok ? "PASS" : "FAIL");
        free(s_cl);
        free(s_d1);
        free(s_st);
    }
    printf("SUMMARY: %u/%zu PASSED\n", passed, ncases);
    return (passed == ncases) ? 0 : 1;
}
