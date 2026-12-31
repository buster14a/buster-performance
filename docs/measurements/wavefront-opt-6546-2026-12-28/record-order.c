// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone diagnostic using the same test fixture as the checked-in regression.
#define main embedded_opt_test
#include "opt.c"
#undef main

static const struct
{
    const char* prefix;
    const char* decl;
    const char* suffix;
    uint32_t align;
    bool packed;
    bool alias;
} facts[] = {
    { "__attribute__((packed, aligned(16))) ", "A", "", 16u, true, false },
    { "__attribute__((packed)) ", "B", "", 0u, true, false },
    { "", "C", " __attribute__((aligned(32)))", 32u, false, false },
    { "", "D", " __attribute__((may_alias))", 0u, false, true },
    { "__attribute__((may_alias)) ", "E", "", 0u, false, true },
    { "__attribute__((aligned(8))) ", "F", "", 8u, false, false },
    { "", "G", " __attribute__((packed))", 0u, true, false },
    { "", "H", "", 0u, false, false },
};

int main(void)
{
    WfOptCfg cfg = wf_opt_test_default_cfg();
    cfg.capture_only = true;
    char src[2048];
    uint32_t errors = 0u;
    puts("scope\ttile\tfirst\tcase\tdeferred\tpacked\talign\talias\tmatch");
    for (uint32_t outer = 0u; outer < 2u; ++outer)
    {
        size_t n = (size_t)snprintf(src, sizeof(src), "%s", outer ? "struct Wrapper {\n" : "");
        for (unsigned i = 0u; i < 8u; ++i)
        {
            n += (size_t)snprintf(src + n, sizeof(src) - n, "%s %s%s { char x; int y; }%s %s;\n",
                                  i == 5u ? "union" : "struct", facts[i].prefix, facts[i].decl,
                                  facts[i].suffix, outer ? facts[i].decl : "");
        }
        if (outer)
        {
            n += (size_t)snprintf(src + n, sizeof(src) - n, "};\n");
        }
        for (unsigned i = 0u; i < 8u; ++i)
        {
            n += (size_t)snprintf(src + n, sizeof(src) - n, "%s %s *p%s;\n",
                                  i == 5u ? "union" : "struct", facts[i].decl, facts[i].decl);
        }
        if (n >= sizeof(src)) return 2;
        for (uint32_t tile = 0u; tile <= 64u; tile += 64u)
        {
            for (unsigned pass = 0u; pass < 2u; ++pass)
            {
                if (!wf_opt_test_compile_mem(src, &cfg, tile)) return 3;
                for (unsigned i = 0u; i < 8u; ++i)
                {
                    const uint32_t sid = wf_tag_struct_sid(&t_eng, wf_opt_test_find_ident(&t_eng, facts[i].decl));
                    if (!sid || sid > t_eng.struct_count) return 4;
                    const bool deferred = wf_si_is_lazy(&t_eng.structs[sid]);
                    if (pass) wf_ensure_struct_parsed(&t_eng, sid);
                    char name[3] = { 'p', facts[i].decl[0], 0 };
                    const WfOptType* p = wf_opt_test_type_of(&t_eng, name);
                    if (p == NULL || p->kind != WF_OPT_TY_POINTER || !p->target || p->target >= t_opt.type_count) return 5;
                    const WfOptType* t = &t_opt.types[p->target];
                    const bool packed = (t->flags & BUSTER_WF_OPT_TF_PACKED) != 0u;
                    const bool alias = (t->flags & BUSTER_WF_OPT_TF_MAY_ALIAS) != 0u;
                    const bool match = t->kind == (i == 5u ? WF_OPT_TY_UNION : WF_OPT_TY_STRUCT) && t->target == sid &&
                                       packed == facts[i].packed && t->align == facts[i].align && alias == facts[i].alias &&
                                       (t->tbaa_class == BUSTER_WF_TBAA_UNIVERSAL) == alias &&
                                       wf_si_is_lazy(&t_eng.structs[sid]) == (deferred && !pass);
                    wf_ensure_struct_parsed(&t_eng, sid);
                    if (t_eng.failed || p != wf_opt_test_type_of(&t_eng, name)) return 6;
                    printf("%s\t%u\t%s\t%s\t%u\t%u\t%u\t%u\t%u\n",
                           outer ? "nested" : "file", tile, pass ? "layout" : "pointer",
                           facts[i].decl, deferred, packed, t->align, alias, match);
                    errors += !match;
                }
            }
        }
    }
    return errors != 0u;
}
