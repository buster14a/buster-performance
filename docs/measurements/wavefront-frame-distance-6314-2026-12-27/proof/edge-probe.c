#define main b2_program_main
#include "wf_opt_b2_test.c"
#undef main
int main(void)
{
    static const char ir[] =
        "fn @edge() -> i32 [auto] {\nbb0:\n  %0:ptr = alloca size 16 align 16\n"
        "  %1:i64 = iconst 0xffffffff80000040\n  %2:ptr = ptradd %0, %1\n  %3:i32 = load %2 align 1 alias 0\n  ret %3\n}\n"
        "fn @under() -> i32 [auto] {\nbb0:\n  %0:ptr = alloca size 16 align 16\n"
        "  %1:i64 = iconst 0xffffffff8000003f\n  %2:ptr = ptradd %0, %1\n  %3:i32 = load %2 align 1 alias 0\n  ret %3\n}\n"
        "fn @min() -> i32 [auto] {\nbb0:\n  %0:ptr = alloca size 16 align 16\n"
        "  %1:i64 = iconst 0xffffffff80000000\n  %2:ptr = ptradd %0, %1\n  %3:i32 = load %2 align 1 alias 0\n  ret %3\n}\n";
    char why[256] = "out of memory";
    B2xSuite s;
    memset(&s, 0, sizeof(s));
    bool ok = wf_opt_mod_init(&s.mod, UINT64_C(16) << 20) && wf_opt_ir_arena_init(&s.scratch, UINT64_C(16) << 20) &&
              wf_opt_parse_ir(ir, sizeof(ir) - 1u, &s.mod, why, sizeof(why)) && s.mod.func_count == 3u &&
              wf_opt_verify_module(&s.scratch, &s.mod).ok && b2x_compile(&s.code, &s.mod);
    if (!ok)
    {
        fprintf(stderr, "parse %u: %s\n", s.mod.func_count, why);
    }
    else
    {
        for (uint32_t i = 0u; i < s.mod.func_count; i += 1u)
        {
            WfOptB2VerifyErr err = { 0 };
            const bool accepted = b2x_accepted(&s, i, &err);
            printf("fn=%u verify=%u msg=%s\n", i, accepted, accepted ? "-" : err.msg);
            const WfOptB2FuncOut* const out = &s.code.outs[i];
            for (uint32_t j = 0u; j < out->pmop_count; j += 1u)
            {
                const WfOptPhysMop m = out->pmops[j];
                printf("op=%u frame=%d disp=%d\n", m.op, (m.flags & BUSTER_WF_PMOP_F_MEM_FRAME) != 0, m.disp);
            }
            ok &= accepted;
        }
    }
    b2x_free(&s.code);
    wf_opt_ir_arena_destroy(&s.scratch);
    wf_opt_mod_destroy(&s.mod);
    return ok ? 0 : 1;
}
