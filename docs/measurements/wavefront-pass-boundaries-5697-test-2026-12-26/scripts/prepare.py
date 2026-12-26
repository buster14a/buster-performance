"""Generate two disposable harnesses. The timed build uses only the original kernels."""
from pathlib import Path

harness = Path("srcroot/tools/wavefront/wf_opt_b2_test.c").read_text()
kernels = Path("srcroot/src/buster/compiler/c_wavefront_opt_b2_soa.c").read_text()


def once(text, key, replacement):
    assert text.count(key) == 1, key
    return text.replace(key, replacement)


# Count-only pass. Measure the scratch needed by each function and record each
# row actually dispatched, with the sequence of virtual opcodes it emitted.
switch = "                        switch (op)\n                        {\n                            case WF_IR_OP_NOP:"
end = "                        todo = mw & mask;"
count = once(kernels, switch, "                        WfOptMop* row_end = cur_m;\n" + switch)
count = once(count, end, """                        fprintf(visits, "%u %u %u", out->func_idx, op, ty);
                        for (WfOptMop* p = cur_m; p != row_end; ++p)
                            fprintf(visits, " %u", p->op);
                        fputc('\\n', visits);
""" + end)
Path("bin/count.h").write_text(count)
inc = "#include <buster/compiler/c_wavefront_opt_b2_soa.c>"
planner = once(harness, inc, 'static FILE* visits;\n#include "count.h"\n#include "plan.h"')
hook = "    if (ready)\n    {"
planner = once(planner, hook, hook + """
        if (!plan(&smod)) return 3;
        load_only = true;""")
Path("bin/plan.c").write_text(planner)

# Only add one alternative to the original timed Arm B loop. Both schedules
# call the same noinline symbols in the same file at the same addresses.
marker = "                if (run_b && all_ok)\n                {\n                    uint64_t sink = 0u;"
timed = once(harness, inc, inc + '\n#include "schedule.h"')
timed = once(timed, marker, marker + """
                    const char* order = getenv("WF_ORDER");
                    const bool staged = order && order[0] == '1';
                    if (staged && (only_fn || kernel_mask != WF_B2_K_ALL)) return 3;""")
loop = "                        for (uint32_t fi = 0u; fi < smod.func_count && all_ok; fi += 1u)"
timed = once(timed, loop, """                        if (staged)
                        {
                            all_ok = by_stage(&work_b, &smod, &sink, writing_mop ? &mop_wr : NULL);
                            continue;
                        }
""" + loop)
Path("bin/timed.c").write_text(timed)
