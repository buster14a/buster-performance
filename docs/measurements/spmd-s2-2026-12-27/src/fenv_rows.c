// Sweep the optimizing IR independently of instruction-number ranges.
// Recheck the marked rows after the v6 round trip, then remove just
// the row mark. The verifier must identify that operation.
#define _GNU_SOURCE
#include <buster/compiler/opt/ir_text.c>
#include <buster/compiler/opt/verify.c>

typedef struct Op Op;
struct Op
{
    const char* name;
    const char* row;
};

static const Op scalar[] = {
    { "fadd", "f32 = fadd.fenv %0, %0" }, { "fsub", "f64 = fsub.fenv %1, %1" },
    { "fmul", "f32 = fmul.fenv %0, %0" }, { "fdiv", "f64 = fdiv.fenv %1, %1" },
    { "fneg", "f32 = fneg.fenv %0" }, { "fma", "f64 = fma.fenv %1, %1, %1" },
    { "fcmp", "i1 = fcmp.fenv oeq %1, %1" },
    { "fptrunc", "f32 = fptrunc.fenv %1" }, { "fpext", "f64 = fpext.fenv %0" },
    { "sitofp", "f32 = sitofp.fenv %2" }, { "uitofp", "f64 = uitofp.fenv %2" },
    { "fptosi", "i64 = fptosi.fenv %0" }, { "fptoui", "i64 = fptoui.fenv %1" },
};

static const Op x86[] = {
    { "sqrt", "f32 = x86.un.fenv sqrt %0" },
    { "cvtss2si", "i64 = x86.un.fenv cvtss2si %0" },
    { "cvtsd2si", "i64 = x86.un.fenv cvtsd2si %1" },
};

static const char* const vectors[] = {
    "addps", "addpd", "subps", "subpd", "mulps", "mulpd", "divps", "divpd", "cmpps", "cmppd",
    "cmp.f32", "cmp.f64", "min.f32", "min.f64", "max.f32", "max.f64",
    "madd.f32", "madd.f64", "msub.f32", "msub.f64", "nmadd.f32", "nmadd.f64", "nmsub.f32", "nmsub.f64",
    "sqrt.f32", "sqrt.f64", "round.f32", "round.f64",
    "cvt.i32.f32", "cvt.i32.f64", "cvt.u32.f32", "cvt.u32.f64",
    "cvt.i64.f32", "cvt.i64.f64", "cvt.u64.f32", "cvt.u64.f64",
    "cvt.f32.i32", "cvt.f32.i64", "cvt.f32.u32", "cvt.f32.u64",
    "cvt.f64.i32", "cvt.f64.i64", "cvt.f64.u32", "cvt.f64.u64", "cvt.f32.f64", "cvt.f64.f32",
};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
static unsigned pairs;

static bool test(const char* operation)
{
    char text[1024];
    snprintf(text, sizeof(text),
             "fn @f(f32, f64, i64) -> void [auto, fenv, x86-64-v4] {\nbb0:\n"
             "  %%0:f32 = param 0\n  %%1:f64 = param 1\n  %%2:i64 = param 2\n"
             "  %%3:v128 = fconst 0x0 0x0\n  %%4:v256 = fconst 0x0 0x0\n  %%5:v512 = fconst 0x0 0x0\n"
             "  %%6:k8 = iconst 0xff\n  %%7:k16 = iconst 0xffff\n  %%8:%s\n  ret\n}\n", operation);
    WfOptModule original = { 0 }, copy = { 0 };
    WfOptIrArena scratch = { 0 };
    char error[256] = { 0 };
    uint8_t bytes[16384];
    size_t n = 0;
    bool ok = wf_opt_mod_init(&original, 16u << 20) && wf_opt_mod_init(&copy, 16u << 20) &&
              wf_opt_ir_arena_init(&scratch, 4u << 20) &&
              wf_opt_parse_ir(text, strlen(text), &original, error, sizeof(error)) &&
              wf_opt_dump_bin(&original, bytes, sizeof(bytes), &n) && bytes[8] == 6 &&
              wf_opt_load_bin(bytes, n, &copy, error, sizeof(error));
    if (ok)
    {
        WfOptFunc* const fn = &copy.funcs[0];
        WfOptVerifyResult result = wf_opt_verify_module(&scratch, &copy);
        ok = result.ok && (fn->flags & BUSTER_WF_IR_FN_FENV) && (fn->insts[8].flags & BUSTER_WF_IR_F_FP_FENV);
        if (ok)
        {
            fn->insts[8].flags &= ~BUSTER_WF_IR_F_FP_FENV;
            result = wf_opt_verify_module(&scratch, &copy);
            ok = !result.ok && result.err == WF_VERIFY_ERR_FLAGS && result.inst_idx == 8u &&
                 strstr(result.msg, "unmarked floating-point") != NULL;
            fn->flags &= ~BUSTER_WF_IR_FN_FENV;
            ok = ok && wf_opt_verify_module(&scratch, &copy).ok;
        }
        if (!ok)
        {
            snprintf(error, sizeof(error), "verify result %d, %s", result.err, result.msg[0] ? result.msg : "ok");
        }
    }
    if (!ok)
    {
        fprintf(stderr, "FAIL %s (%s)\n", operation, error);
    }
    pairs += ok;
    wf_opt_ir_arena_destroy(&scratch);
    wf_opt_mod_destroy(&copy);
    wf_opt_mod_destroy(&original);
    return ok;
}

static bool check_vector(unsigned v, unsigned bits)
{
    const char* const name = wf_ir_vec_names[v];
    const uint8_t op = wf_ir_vec_op(v);
    const char* const type = wf_ir_op_names[op];
    const unsigned imm = strncmp(name, "round.", 6) == 0 ? 8u : 0u;
    const bool conversion = strncmp(name, "cvt.", 4) == 0;
    const unsigned src = conversion && name[5] == '3' && name[9] == '6' && bits > 128 ? bits / 2 : bits;
    const unsigned dst = conversion && name[5] == '6' && name[9] == '3' && bits > 128 ? bits / 2 : bits;
    const unsigned reg = src == 128 ? 3 : src == 256 ? 4 : 5;
    char row[128];
    if (op == WF_IR_OP_VEC_CMP)
    {
        const bool wide = bits == 512 && strcmp(name, "cmp.f32") == 0;
        snprintf(row, sizeof(row), "k%u = vec.cmp.fenv %s %%%u, %%%u, %%%u imm 1", wide ? 16 : 8, name, reg, reg, wide ? 7 : 6);
    }
    else if (op == WF_IR_OP_VEC_UN)
    {
        snprintf(row, sizeof(row), "v%u = %s.fenv %s %%%u imm %u", dst, type, name, reg, imm);
    }
    else if (op == WF_IR_OP_VEC_BIN)
    {
        snprintf(row, sizeof(row), "v%u = %s.fenv %s %%%u, %%%u imm 0", dst, type, name, reg, reg);
    }
    else
    {
        snprintf(row, sizeof(row), "v%u = %s.fenv %s %%%u, %%%u, %%%u imm 0", dst, type, name, reg, reg, reg);
    }
    return test(row);
}

int main(void)
{
    bool ok = true;
    unsigned nr = 0, nx = 0, nv = 0;
    for (unsigned i = 0; i < WF_IR_OP_COUNT; ++i)
    {
        bool expected = false;
        for (unsigned j = 0; j < COUNT(scalar); ++j)
        {
            if (strcmp(scalar[j].name, wf_ir_op_names[i]) == 0)
            {
                expected = true;
                nr++;
                ok &= test(scalar[j].row);
            }
        }
        ok &= wf_ir_fp_row(i, 0) == expected;
    }
    for (unsigned i = 0; i < WF_X86_COUNT; ++i)
    {
        bool expected = false;
        for (unsigned j = 0; j < COUNT(x86); ++j)
        {
            if (strcmp(x86[j].name, wf_ir_x86_names[i]) == 0)
            {
                expected = true;
                nx++;
                ok &= test(x86[j].row);
            }
        }
        ok &= wf_ir_fp_row(WF_IR_OP_X86_UN, wf_ir_vec_pack(i, 0)) == expected;
    }
    for (unsigned i = 0; i < WF_VEC_COUNT; ++i)
    {
        bool expected = false;
        for (unsigned j = 0; j < COUNT(vectors); ++j)
        {
            if (strcmp(vectors[j], wf_ir_vec_names[i]) == 0)
            {
                expected = true;
                nv++;
                for (unsigned bits = 128; bits <= 512; bits *= 2)
                {
                    if (bits == 128 || (strcmp(vectors[j], "cmpps") && strcmp(vectors[j], "cmppd")))
                    {
                        ok &= check_vector(i, bits);
                    }
                }
            }
        }
        ok &= wf_ir_fp_row(wf_ir_vec_op(i), wf_ir_vec_pack(i, 0)) == expected;
    }
    ok &= nr == COUNT(scalar) && nx == COUNT(x86) && nv == COUNT(vectors);
    printf("%u/%u scalar opcodes, %u/%u x86 instructions and %u/%u vector operations require marks\n", nr, WF_IR_OP_COUNT, nx, WF_X86_COUNT, nv, WF_VEC_COUNT);
    printf("%u v6 round trips and marked, unmarked and FENV-off verifier checks %s\n", pairs, ok ? "PASS" : "FAIL");
    return !ok;
}
