// Shared by this record's programs: loads a WFIRBIN1 dump and runs B2's kernels over it.
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <buster/compiler/c_wavefront_opt_b2_soa.c>
#include <buster/compiler/c_wavefront_opt_b2_edge.c>

static WfOptModule mod;
static WfOptSoAModule soa;
static WfOptB2Work work;

static void die(const char* what, const char* name)
{
    fprintf(stderr, "%s: %s\n", what, name);
    exit(1);
}

static void* read_file(const char* path, size_t* size)
{
    FILE* const f = fopen(path, "rb");
    if (f == NULL || fseek(f, 0, SEEK_END) != 0)
    {
        die("cannot open", path);
    }
    *size = (size_t)ftell(f);
    rewind(f);
    void* const bytes = malloc(*size + 1);
    if (bytes == NULL || fread(bytes, 1, *size, f) != *size)
    {
        die("cannot read", path);
    }
    fclose(f);
    return bytes;
}

static void load_dump(const char* path)
{
    size_t size = 0;
    const uint8_t* const bytes = read_file(path, &size);
    const uint64_t gib = UINT64_C(1) << 30;
    if (!wf_opt_mod_init_ex(&mod, gib / 2, 65536u, 16384u, 131072u, 4u << 20, 32u << 20, 131072u) ||
        !wf_opt_load_bin(bytes, size, &mod) || !wf_b2_soa_build_from_mod(&mod, &soa, gib) || !wf_b2_work_init(&work, gib))
    {
        die("cannot load", path);
    }
}

static WfOptB2FuncOut run_b2(uint32_t fi, uint32_t kernels)
{
    WfOptB2FuncOut out;
    if (!wf_b2_soa_run_func(&work, &soa.funcs[fi], fi, kernels, false, &out))
    {
        die("B2 refused a function of", "the dump");
    }
    return out;
}

static const char* fn_name(uint32_t fi)
{
    static char name[256];
    const WfOptSymbol* const s = &mod.syms[mod.funcs[fi].sym_id];
    snprintf(name, sizeof(name), "%.*s", (int)s->name_len, mod.str_pool + s->name_off);
    return name;
}

static bool is_phi(const WfOptFunc* fn, uint32_t i)
{
    return fn->insts[i].op == WF_IR_OP_PHI || fn->insts[i].op == WF_IR_OP_PHI2;
}

static bool is_call(const WfOptFunc* fn, uint32_t i)
{
    return fn->insts[i].op >= WF_IR_OP_CALL && fn->insts[i].op <= WF_IR_OP_CALL_HELPER;
}

static bool is_live(const WfOptB2FuncOut* out, uint32_t i)
{
    return ((out->live_bits[i >> 6] >> (i & 63u)) & 1u) != 0u;
}

static uint32_t phi_arg_count(const WfOptFunc* fn, uint32_t i)
{
    return fn->insts[i].op == WF_IR_OP_PHI2 ? 2u : wf_ir_aux_hi(fn->aux[i].imm_u64);
}

static uint32_t phi_arg(const WfOptFunc* fn, uint32_t i, uint32_t k)
{
    const WfOptInst* const in = &fn->insts[i];
    return in->op != WF_IR_OP_PHI2 ? fn->phi_args[wf_ir_aux_lo(fn->aux[i].imm_u64) + k] : k == 0u ? in->op0 : in->op1;
}

// The values a row that is not a phi reads. `list` has room for the function's call arguments and three more.
static uint32_t operands(const WfOptFunc* fn, uint32_t i, uint32_t* list)
{
    const WfOptInst* const in = &fn->insts[i];
    const uint32_t which = wf_ir_op_remap_tbl[in->op];
    uint32_t n = 0;
    if ((which & 1u) != 0u)
    {
        list[n++] = in->op0;
    }
    if ((which & 2u) != 0u)
    {
        list[n++] = in->op1;
        list[n++] = in->op2;
    }
    if (is_call(fn, i))
    {
        const uint32_t first = wf_ir_aux_lo(fn->aux[i].imm_u64), count = wf_ir_aux_hi(fn->aux[i].imm_u64);
        for (uint32_t k = 0; k < count && first + k < fn->call_arg_count; k++)
        {
            list[n++] = fn->call_args[first + k];
        }
    }
    return n;
}
