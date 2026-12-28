// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Separate control to locate the scope boundary of the -O0 prototype.
// Counts numerical events only. The observer never publishes custom output.
#define _GNU_SOURCE
#define BUSTER_WF_ENABLE_TRACE 0
#define BUSTER_WF_OPT 1
#define BUSTER_WF_IR_SINK 1
#define BUSTER_WF_OPT_CODEGEN 1
#include <buster/compiler/unit.c>
#include <buster/compiler/opt/codegen.c>
#define BUSTER_WF_CC_TOOL "buster-opt"
#include <buster/compiler/cli.c>
#include <buster/compiler/opt/cli.c>
#include <assert.h>

#ifdef NDEBUG
#error Keep assertions enabled
#endif
static WfEngine unit;
static WfOptCtx opt;
static WfCli args;
static bool watch;
static unsigned passes, simple, one, eager, deferred, checks, tries, appends, lookups;

__attribute__((no_instrument_function))
void __cyg_profile_func_enter(void* fn, void* site)
{
    (void)site;
    if (!watch) return;
    if (fn == (void*)wf_opt_finish_unit_cold) ++passes;
    else if (fn == (void*)wf_emit_referenced_inlines_cold) ++simple;
    else if (fn == (void*)wf_emit_one_deferred_inline_cold) ++one;
    else if (fn == (void*)wf_opt_lower_captured_fallback_fn)
    {
        if (unit.emitting_deferred) ++deferred;
        else ++eager;
    }
    else if (fn == (void*)wf_opt_codegen_check_left) ++checks;
    else if (fn == (void*)wf_opt_codegen_try) ++tries;
    else if (fn == (void*)wf_opt_codegen_append) ++appends;
    else if (fn == (void*)wf_opt_names_for) ++lookups;
}

__attribute__((no_instrument_function))
void __cyg_profile_func_exit(void* fn, void* site) { (void)fn; (void)site; }

int main(int argc, char** argv)
{
    args.tool = "route";
    WfOptCfg cfg = {.opt_active=true,.opt_level=WF_OPT_O0,.arch=WF_OPT_ARCH_X86_64,.fp_contract=WF_OPT_FP_CONTRACT_ON};
    uint32_t tile = 0;
    for (int i = 1; i < argc; ++i)
    {
        if (!strcmp(argv[i],"--tile-target") && i+1 < argc) tile = (uint32_t)strtoul(argv[++i],NULL,10);
        else if (!wf_opt_cli_take(&args,&cfg,argc,argv,&i)) wf_cli_take(&args,argc,argv,&i);
    }
    assert(cfg.opt_level == WF_OPT_O2 && !cfg.record_path && !cfg.force_capture);
    assert(wf_cli_check(&args) && args.in_count == 1 && args.out_path);
    assert(wf_engine_init_ex(&unit,BUSTER_WF_SLAB_BYTES,BUSTER_WF_INIT_UNITY));
    assert(wf_opt_init_cold(&unit,&opt,&cfg));
    wf_cli_apply(&args,&unit);
    unit.tile_target = tile;
    unit.hdr_compose = true;
    unit.pre_pool_off = true;
    watch = true;
    bool ok = wf_compile_unit_pooled(&unit,args.in_files[0],false);
    watch = false;
    if (!ok) fprintf(stderr,"route control failed: %s\n",unit.fail_reason);
    assert(ok && passes == 1 && opt.unit_finished);
    unsigned listed = 0, emitted = 0, fallback = 0, later = 0, tokens = 0, fallback_tokens = 0;
    for (unsigned j = 0; j < opt.store.fn_count; ++j)
    {
        WfOptFnDesc d = opt.store.fns[j];
        bool delayed = d.flags&BUSTER_WF_OPT_FN_DEFERRED_INLINE;
        listed += delayed;
        if (!(d.flags&BUSTER_WF_OPT_FN_EMITTED)) continue;
        ++emitted;
        if (delayed)
        {
            ++later;
            tokens += d.tok_count;
        }
        if (d.flags&BUSTER_WF_OPT_FN_FELL_BACK_O0)
        {
            ++fallback;
            fallback_tokens += d.tok_count;
        }
    }
    assert(eager+deferred == emitted && deferred == later && fallback == opt.stats.fallback_fns);
    printf("%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%llu\n",
           opt.store.fn_count,listed,eager,deferred,checks,tries,appends,fallback,tokens,fallback_tokens,
           lookups,opt.store.name_count,unit.inl_def_count,simple,one,unit.text_used,
           (unsigned long long)opt.stats.capture_total_bytes);
    assert(wf_write_elf_file(&unit,args.out_path));
    wf_engine_destroy(&unit);
}
