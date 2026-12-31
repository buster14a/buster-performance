// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Use the checkout's test loader, then check each declared layer directly.
// No expected type is built by calling the frontend's type constructors.
#define main opt_suite_main
#include "opt.c"
#undef main

enum { BLOCK = 16, CASES = 1024 };
static const char* const spellings[] = {
    "", "const", "volatile", "const volatile", "restrict",
    "const restrict", "volatile restrict", "const volatile restrict"
};

static unsigned base_quals(unsigned n)
{
    return (n & 3u) | (n & 4u ? BUSTER_WF_OPT_Q_ATOMIC : 0u);
}

static int write_block(char* buf, size_t capacity, unsigned base)
{
    size_t pos = 0u;
    for (unsigned n = base; n < base + BLOCK; ++n)
    {
        int len = snprintf(buf + pos, capacity - pos,
            "typedef %s %s int I%u;\n"
            "typedef I%u * %s M%u;\n"
            "typedef M%u Cell%u%s;\n"
            "typedef Cell%u * %s T%u;\n"
            "extern T%u orig%u, untouched%u;\n"
            "extern __typeof__(orig%u) copy%u;\n"
            "typedef T%u (*Proc%u)(T%u);\n"
            "extern Proc%u callback%u;\n"
            "struct Box%u { T%u field; long other; };\n"
            "struct Box%u instance%u;\n",
            spellings[n & 3u], n & 4u ? "_Atomic" : "", n,
            n, spellings[(n >> 3) & 7u], n,
            n, n, n & 512u ? "[3]" : "",
            n, spellings[(n >> 6) & 7u], n,
            n, n, n,
            n, n,
            n, n, n,
            n, n,
            n, n,
            n, n);
        if (len < 0 || (size_t)len >= capacity - pos) return 1;
        pos += (size_t)len;
    }
    return 0;
}

static uint32_t find_name(const char* prefix, unsigned n)
{
    char text[48];
    snprintf(text, sizeof(text), "%s%u", prefix, n);
    uint32_t name = wf_opt_test_find_ident(&t_eng, text);
    if (!name || name >= t_opt.ident_meta_cap)
    {
        fprintf(stderr, "missing %s\n", text);
        exit(2);
    }
    return name;
}

static bool matches(unsigned n, WfOptTypeId t, const char* place, unsigned mode, unsigned tile)
{
    const unsigned expected[][3] = {
        { WF_OPT_TY_POINTER, (n >> 6) & 7u, 0u },
        { WF_OPT_TY_ARRAY, 0u, 3u },
        { WF_OPT_TY_POINTER, (n >> 3) & 7u, 0u },
        { WF_OPT_TY_INT, base_quals(n), 0u },
    };
    bool ok = true;
    for (unsigned i = 0; i < 4; ++i)
    {
        if (i == 1u && !(n & 512u)) continue;
        if (!t || t >= t_opt.type_count)
        {
            fprintf(stderr, "%u %u %u %s missing layer %u\n", n, mode, tile, place, i);
            ok = false;
            break;
        }
        const WfOptType* type = &t_opt.types[t];
        if (type->kind != expected[i][0] || type->quals != expected[i][1] ||
            (type->kind == WF_OPT_TY_ARRAY && type->aux != expected[i][2]))
        {
            fprintf(stderr, "%u %u %u %s layer %u got %u %u %u expected %u %u %u\n",
                    n, mode, tile, place, i, type->kind, type->quals, type->aux, expected[i][0], expected[i][1], expected[i][2]);
            ok = false;
            break;
        }
        t = type->target;
    }
    return ok;
}

static int verify_case(unsigned n, unsigned mode, unsigned tile, unsigned* checked)
{
    const uint32_t sid = wf_tag_struct_sid(&t_eng, find_name("Box", n));
    if (!sid || sid > t_eng.struct_count) return 2;
    wf_ensure_struct_parsed(&t_eng, sid);
    uint32_t fi = t_eng.structs[sid].first_field;
    if (!fi || fi > t_eng.struct_field_count) return 3;
    uint32_t next = t_eng.struct_fields[fi].next_field;
    if (!next || next > t_eng.struct_field_count) return 4;
    const uint32_t unused = find_name("untouched", n);
    const uint32_t cb = find_name("callback", n);
    const bool early = mode == 2u;
    if (early != (t_opt.ident_meta[unused].opt_ty != 0u) ||
        early != (t_opt.ident_meta[cb].opt_ty != 0u) ||
        early != (t_opt.field_meta[next].opt_ty != 0u)) return 5;
    const char* const places[] = { "orig", "copy", "T", "field", "param", "result" };
    for (unsigned i = 0; i < 6u; ++i)
    {
        const unsigned index = mode == 1u ? 5u - i : i;
        WfOptTypeId type = 0;
        if (index < 3u) type = wf_opt_ident_type(&t_eng, find_name(places[index], n));
        else if (index == 3u) type = wf_opt_field_type(&t_eng, fi);
        else
        {
            WfOptTypeId id = wf_opt_ident_type(&t_eng, cb);
            const WfOptType* p = &t_opt.types[id];
            if (!id || p->kind != WF_OPT_TY_POINTER || p->target >= t_opt.type_count) return 6;
            const WfOptType* f = &t_opt.types[p->target];
            if (f->kind != WF_OPT_TY_FUNC || f->target >= t_opt.fn_sig_count) return 7;
            const WfOptFnSig* s = &t_opt.fn_sigs[f->target];
            if (s->nparams != 1 || s->is_kr || s->is_variadic) return 8;
            type = index == 4u ? wf_opt_test_sig_type(s, 0u) : s->ret_ty;
        }
        checked[index] += matches(n, type, places[index], mode, tile);
    }
    if (!early && (t_opt.ident_meta[unused].opt_ty || t_opt.field_meta[next].opt_ty)) return 9;
    return t_eng.failed ? 10 : 0;
}

int main(int argc, char** argv)
{
    char source[16384];
    if (argc == 2 && !strcmp(argv[1], "--source"))
    {
        for (unsigned b = 0; b < CASES; b += BLOCK)
        {
            if (write_block(source, sizeof(source), b) != 0 || fputs(source, stdout) == EOF) return 1;
        }
        return 0;
    }
    unsigned bad = 0;
    puts("mode\ttile\tcases\tobject\tcopy\ttypedef\tfield\tparam\tresult");
    for (unsigned mode = 0; mode < 3u; ++mode)
    {
        for (unsigned tile = 0; tile <= 64u; tile += 64u)
        {
            WfOptCfg cfg = wf_opt_test_default_cfg();
            cfg.capture_only = true;
            cfg.eager_decls = mode == 2u;
            unsigned checked[6] = { 0 };
            for (unsigned b = 0; b < CASES; b += BLOCK)
            {
                if (write_block(source, sizeof(source), b) != 0 || !wf_opt_test_compile_mem(source, &cfg, tile))
                {
                    fprintf(stderr, "compile at %u mode %u tile %u\n", b, mode, tile);
                    return 1;
                }
                for (unsigned i = 0; i < BLOCK; ++i)
                {
                    unsigned n = b + (mode == 1u ? BLOCK - 1u - i : i);
                    int rc = verify_case(n, mode, tile, checked);
                    if (rc)
                    {
                        fprintf(stderr, "control %d at %u mode %u tile %u\n", rc, n, mode, tile);
                        return 2;
                    }
                }
            }
            printf("%u\t%u\t%u", mode, tile, CASES);
            for (unsigned i = 0; i < 6u; ++i)
            {
                printf("\t%u", checked[i]);
                bad += checked[i] != CASES;
            }
            putchar('\n');
        }
    }
    wf_engine_destroy(&t_eng);
    return bad != 0u;
}
