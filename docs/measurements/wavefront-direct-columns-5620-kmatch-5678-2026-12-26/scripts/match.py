"""Instrument the original switch for a separate, untimed oracle build."""
from pathlib import Path

driver = Path("srcroot/tools/wavefront/wf_opt_b2_test.c").read_text()
kernels = Path("srcroot/src/buster/compiler/c_wavefront_opt_b2_soa.c").read_text()


def once(text, key, replacement):
    assert text.count(key) == 1, key
    return text.replace(key, replacement)


inc = "#include <buster/compiler/c_wavefront_opt_b2_soa.c>"
switch = "                        switch (op)\n                        {\n                            case WF_IR_OP_NOP:"
end = "                        todo = mw & mask;"
hook = "    if (ready)\n    {"
kernels = once(kernels, switch, "                        WfOptMop* row_end = cur_m;\n" + switch)
kernels = once(kernels, end, r"""                        fprintf(trace, "%u %u %u %u %u", out->func_idx, i, op, ty, key(sf, i));
                        for (WfOptMop* p = cur_m; p != row_end; ++p) fprintf(trace, " %u", p->op);
                        fputc('\n', trace);
""" + end)
Path("bin/count.h").write_text(kernels)
plan = once(driver, inc, r"""#include "key.h"
static FILE* trace;
#include "count.h"

static void collect(const WfOptSoAModule* mod)
{
    WfOptB2Work work;
    trace = fopen("bin/trace", "w");
    if (!trace || !wf_b2_work_init(&work, 512u << 20)) abort();
    for (uint32_t fi = 0; fi < mod->func_count; ++fi) {
        const WfOptSoAFunc* sf = &mod->funcs[fi];
        WfB2SoaCtx ctx;
        WfOptB2FuncOut out;
        wf_b2_work_reset_fn(&work);
        if (!wf_b2_soa_live_dce(&work, sf, fi, &out, &ctx) ||
            !wf_b2_soa_match(&work, sf, &out, &ctx)) abort();
    }
    wf_b2_work_destroy(&work);
    if (fclose(trace)) abort();
}""")
plan = once(plan, hook, hook + "\n        collect(&smod);\n        load_only = true;")
Path("bin/plan.c").write_text(plan)

timed = once(driver, inc, inc + '\n#include "batch.h"')
timed = once(timed, hook, hook + "\n        run_batches(&smod);\n        load_only = true;")
Path("bin/match.c").write_text(timed)
