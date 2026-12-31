// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Diagnose dumps whose complete byte comparisons already failed. Print all differing
// instructions and verify that undoing alias changes and added volatile flags explains
// every byte (including the regenerated checksum). No original dump is modified.
#define _GNU_SOURCE
#include <buster/compiler/opt/ir.c>

typedef struct Dump Dump;
struct Dump
{
    WfOptModule module;
    uint8_t* buf;
    size_t len;
};

static bool read_dump(const char* path, Dump* dump)
{
    FILE* const file = fopen(path, "rb");
    bool ok = false;
    if (file != NULL && fseek(file, 0, SEEK_END) == 0)
    {
        dump->len = (size_t)ftell(file);
        rewind(file);
        dump->buf = malloc(dump->len);
        const WfOptBinHdr* const h = (WfOptBinHdr*)dump->buf;
        char err[512] = { 0 };
        ok = h && dump->len >= sizeof(*h) && fread(dump->buf, dump->len, 1, file) == 1 &&
             wf_opt_mod_init_ex(&dump->module, UINT64_C(1) << 30, h->sym_count + 1, h->func_count + 1, h->param_used + 1, h->str_used + 1, h->data_used + 1, h->reloc_count + 1) &&
             wf_opt_load_bin(dump->buf, dump->len, &dump->module, err, sizeof(err));
        if (!ok)
        {
            fprintf(stderr, "%s cannot load %s\n", path, err);
        }
        fclose(file);
    }
    return ok;
}

int main(int argc, char** argv)
{
    Dump d[2] = { 0 };
    bool ok = argc == 3 && read_dump(argv[1], &d[0]) && read_dump(argv[2], &d[1]);
    WfOptModule* const a = &d[0].module;
    WfOptModule* const b = &d[1].module;
    ok = ok && d[0].len == d[1].len && a->func_count == b->func_count;
    for (uint32_t i = 0u; ok && i < a->func_count; i += 1u)
    {
        const WfOptFunc* const x = &a->funcs[i];
        const WfOptFunc* const y = &b->funcs[i];
        const WfOptSymbol* const sym = &a->syms[x->sym_id];
        ok = x->sym_id == y->sym_id && x->inst_count == y->inst_count;
        for (uint32_t j = 0u; j < x->inst_count && ok; j += 1u)
        {
            if (memcmp(&x->insts[j], &y->insts[j], sizeof(WfOptInst)) != 0 ||
                memcmp(&x->aux[j], &y->aux[j], sizeof(WfOptInstAux)) != 0)
            {
                printf("%s %.*s %u op=%u ty=%u flags=%u:%u alias=%u:%u meta=%u:%u\n", argv[1], (int)sym->name_len, a->str_pool + sym->name_off, j,
                       x->insts[j].op, x->insts[j].ty, x->insts[j].flags, y->insts[j].flags, x->aux[j].alias_id, y->aux[j].alias_id,
                       x->aux[j].meta, y->aux[j].meta);
                y->aux[j].alias_id = x->aux[j].alias_id;
                if (y->insts[j].flags == (x->insts[j].flags | BUSTER_WF_IR_F_VOLATILE))
                {
                    y->insts[j].flags = x->insts[j].flags;
                }
            }
        }
    }
    size_t len = 0u;
    ok = ok && wf_opt_dump_bin(b, d[1].buf, d[1].len, &len) && len == d[0].len && memcmp(d[0].buf, d[1].buf, len) == 0;
    if (!ok)
    {
        fprintf(stderr, "%s has differences beyond alias IDs and additional volatile flags.\n", argv[1]);
    }
    for (unsigned arm = 0u; arm < 2u; arm += 1u)
    {
        if (d[arm].buf != NULL)
        {
            wf_opt_mod_destroy(&d[arm].module);
            free(d[arm].buf);
        }
    }
    return ok ? 0 : 1;
}
