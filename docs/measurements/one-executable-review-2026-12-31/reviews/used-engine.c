// A used engine against a new one: compiles one unit with settings FROM, then with TO, and compares the macros with a new engine that has TO.
// clang $(build.sh print-host-flags) -O1 -fno-strict-aliasing -fsigned-char -ffp-contract=off -w -Isrc used-engine.c -o used-engine -lm, from buster's root
// used-engine FROM TO used-engine-unit.c, each 0 to 13 (sets[]). Prints nothing if both have the same. DROP=1 throws the saved macros away.
#define BUSTER_WF_ENABLE_TRACE 0
#define BUSTER_WF_OPT 1
#define BUSTER_WF_IR_SINK 1
#define BUSTER_WF_OPT_CODEGEN 1
#include <buster/compiler/unit.c>
#pragma clang diagnostic ignored "-Wunused-function"
#include <buster/compiler/opt/codegen.c>
#define BUSTER_WF_CC_TOOL "probe"
#include <buster/compiler/cli.c>
#include <buster/compiler/opt/cli.c>
#include <buster/compiler/opt/cli_record.c>
static WfEngine eng[2]; static WfOptCtx ctx[2]; static WfCli cli;
static const char* const names[] = { "__NO_INLINE__", "__OPTIMIZE__", "__OPTIMIZE_SIZE__", "__FAST_MATH__", "__FINITE_MATH_ONLY__", "__NO_MATH_ERRNO__", "__PIC__", "__PIE__", "__AVX2__", "__k8__", "__znver5__", "__GCC_HAVE_SYNC_COMPARE_AND_SWAP_16", "__STRICT_ANSI__" };
#define N (sizeof(names) / sizeof(names[0]))
static uint32_t ask(WfEngine* e, const char* path)
{
    uint32_t set = 0u;
    // One unit a macro would reset in between, so one unit has a declaration for each: the bound names say which.
    const bool ok = wf_compile_unit(e, path, false);
    if (!ok) { fprintf(stderr, "fails: %s\n", e->fail_reason); return UINT32_MAX; }
    for (uint32_t i = 0u; i < N; i += 1u)
    {
        char name[80]; snprintf(name, sizeof(name), "has_%u_", i);
        for (uint32_t id = 1u; id <= e->ident_count; id += 1u)
            if (e->ident_str_len[id] == strlen(name) && memcmp(wf_ident_ptr(e, id), name, strlen(name)) == 0 && e->binds[id] != 0u) set |= 1u << i;
    }
    return set;
}
static WfOptCfg cfg_of(char** argv, int argc)
{
    WfOptCfg cfg; memset(&cfg, 0, sizeof(cfg)); cfg.opt_active = true; cfg.opt_level = WF_OPT_O0; cfg.fp_contract = WF_OPT_FP_CONTRACT_ON;
    for (int i = 0; i < argc; i += 1) if (!wf_opt_cli_take(&cli, &cfg, argc, argv, &i)) { fprintf(stderr, "option %s\n", argv[i]); }
    return cfg;
}
int main(int argc, char** argv)
{
    static char* sets[][3] = { { "-O0", NULL }, { "-O2", NULL }, { "-O2", "-fno-inline", NULL }, { "-Os", NULL }, { "-O2", "-ffast-math", NULL }, { "-O2", "-fno-math-errno", NULL }, { "-O2", "-fPIC", NULL }, { "-O2", "-fPIE", NULL }, { "-O0", "-fPIE", NULL }, { "-O2", "-march=x86-64-v3", NULL }, { "-O0", "-march=x86-64-v3", NULL }, { "-O2", "-march=znver5", NULL }, { "-O2", "-ffp-contract=off", NULL }, { "-O2", "-fwrapv", NULL } };
    const uint32_t count = sizeof(sets) / sizeof(sets[0]);
    const uint32_t from = (uint32_t)atoi(argv[1]), to = (uint32_t)atoi(argv[2]);
    (void)argc;
    uint32_t got[2] = { 0 };
    for (uint32_t w = 0u; w < 2u; w += 1u) // 0: a new engine for TO. 1: one that has compiled with FROM
    {
        const uint32_t first = w == 0u ? to : from;
        int n = 0; while (sets[first][n] != NULL) n += 1;
        WfOptCfg cfg = cfg_of(sets[first], n);
        if (!wf_engine_init_ex(&eng[w], BUSTER_WF_SLAB_BYTES, BUSTER_WF_INIT_ALREADY_ZERO)) return 9;
        eng[w].batch_mode = true;
        if (!wf_opt_init_cold(&eng[w], &ctx[w], &cfg)) return 9;
        eng[w].elf_direct_data = true;
        cli.in_count = 2u; wf_cli_apply(&cli, &eng[w]); eng[w].batch_mode = true;
        if (w == 1u)
        {
            (void)ask(&eng[w], argv[3]); wf_engine_reset_warm(&eng[w]); (void)ask(&eng[w], argv[3]);
            n = 0; while (sets[to][n] != NULL) n += 1;
            const WfOptCfg next = cfg_of(sets[to], n);
            ctx[w].cfg = next;
            ctx[w].cfg.isa_mask = wf_opt_resolve_isa_mask_cold(&ctx[w].cfg);
            eng[w].target_cx16 = (ctx[w].cfg.isa_mask & BUSTER_WF_ISA_CX16) != 0u;
            eng[w].tu_target_mask = wf_opt_tu_target_mask_cold(&ctx[w].cfg);
            if (getenv("DROP") != NULL && eng[w].predef_snap != NULL) eng[w].predef_snap->valid = false;
            wf_engine_reset_warm(&eng[w]);
        }
        got[w] = ask(&eng[w], argv[3]);
    }
    if (got[0] != got[1])
    {
        printf("%s %s -> %s %s:", sets[from][0], sets[from][1] ? sets[from][1] : "", sets[to][0], sets[to][1] ? sets[to][1] : "");
        for (uint32_t i = 0u; i < N; i += 1u) if (((got[0] ^ got[1]) >> i & 1u) != 0u) printf(" %s %s", names[i], (got[1] >> i & 1u) != 0u ? "stays" : "is missing");
        printf("\n");
    }
    return from >= count ? 2 : 0;
}
