// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Inspect complete snapshots only after a raw difference has been recorded.
// Verify a round trip through the neutral loader and identify changed sections.
// Also extract the just-built row set with all module tables for a separate check.
#define main compare_modules
#include "../../irdiff.c"
#undef main

static const char* sections[] = { "header", "blocks", "insts", "aux", "preds", "succs", "phi_args",
                                  "call_args", "switch_cases", "ind_targets", "const_pool", "home_tys", "home_writes" };

int main(int argc, char** argv)
{
    if (argc != 2 || strspn(argv[1], "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-.") != strlen(argv[1]))
        return 2;
    Dump d[2] = { 0 };
    const char* where[] = { "before", "after" };
    uint8_t* current[2] = { 0 };
    size_t count[2] = { 0 };
    for (unsigned a = 0; a < 2; ++a)
    {
        char path[1024];
        if (snprintf(path, sizeof path, "%s/%s", where[a], argv[1]) >= (int)sizeof path ||
            !read_dump(path, &d[a]) || !d[a].module.func_count) return 3;
        WfOptModule mod = d[a].module;
        current[a] = malloc(d[a].len);
        if (!current[a] || !wf_opt_dump_bin(&mod, current[a], d[a].len, count+a) ||
            count[a] != d[a].len || memcmp(d[a].buf, current[a], d[a].len)) return 4;
        mod.funcs += mod.func_count - 1;
        mod.func_count = 1;
        if (!wf_opt_dump_bin(&mod, current[a], d[a].len, count+a)) return 5;
    }
    if (d[0].len != d[1].len || count[0] != count[1]) return 6;
    if (memcmp(current[0], current[1], count[0]))
    {
        for (unsigned a = 0; a < 2; ++a)
        {
            char path[1024];
            if (snprintf(path, sizeof path, "extracted/%s/%s", where[a], argv[1]) >= (int)sizeof path) return 7;
            FILE* out = fopen(path, "wb");
            if (!out || fwrite(current[a], 1, count[a], out) != count[a] || fclose(out)) return 8;
        }
    }
    WfOptModule* m = &d[0].module;
    size_t pos = sizeof(WfOptBinHdr) + m->sym_count * sizeof(WfOptSymbol) +
                 m->param_used * 5u + m->str_used + m->data_used + m->reloc_count * sizeof(WfOptGlobalReloc);
    if (pos > d[0].len || memcmp(d[0].buf, d[1].buf, offsetof(WfOptBinHdr, crc32c)) ||
        memcmp(d[0].buf + 16u, d[1].buf + 16u, pos - 16u)) return 9;
    for (unsigned i = 0; i < m->func_count; ++i)
    {
        WfOptFunc* f = m->funcs + i;
        WfOptSymbol* s = m->syms + f->sym_id;
        const size_t sizes[] = {
            sizeof(WfOptBinFuncHdr), f->block_count * sizeof(WfOptBlock), f->inst_count * sizeof(WfOptInst),
            f->inst_count * sizeof(WfOptInstAux), 4u * f->pred_count, 4u * f->succ_count, 4u * f->phi_arg_count,
            4u * f->call_arg_count, f->switch_case_count * sizeof(WfOptSwitchCase),
            f->ind_target_count * sizeof(WfOptIndTarget), f->const_pool_count * sizeof(WfOptConst128),
            f->home_count, f->home_write_count * sizeof(WfOptHomeWrite)
        };
        for (unsigned section = 0; section < 13; ++section)
        {
            size_t len = sizes[section];
            if (len > d[0].len - pos) return 10;
            if (memcmp(d[0].buf + pos, d[1].buf + pos, len))
            {
                for (size_t j = 0; j < len; ++j)
                {
                    uint8_t b = d[0].buf[pos+j], h = d[1].buf[pos+j];
                    if (b != h)
                        printf("%s\t%u\t%u\t%.*s\t%s\t%zu\t%zu\t%u\t%u\n", argv[1], m->func_count, i+1,
                               (int)s->name_len, m->str_pool + s->name_off, sections[section], j, pos+j, b, h);
                }
            }
            pos += len;
        }
    }
    if (pos != d[0].len) return 11;
    for (unsigned i = 0; i < 2; ++i)
    {
        wf_opt_mod_destroy(&d[i].module);
        free(d[i].buf);
        free(current[i]);
    }
    return ferror(stdout) ? 12 : 0;
}
