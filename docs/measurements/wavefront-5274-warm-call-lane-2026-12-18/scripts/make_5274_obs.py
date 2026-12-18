#!/usr/bin/env python3
"""Create disposable passive call-escape counter copies of base and head for #5274."""
import os
import shutil
import sys

ROOT = sys.argv[1]
BASE = os.path.join(ROOT, "base")
HEAD = os.path.join(ROOT, "head")
OBS_ROOT = os.path.join(ROOT, "obs_src")

if os.path.exists(OBS_ROOT):
    shutil.rmtree(OBS_ROOT)

for arm, src_root in [("base", BASE), ("head", HEAD)]:
    dst = os.path.join(OBS_ROOT, arm)
    shutil.copytree(os.path.join(src_root, "src"), os.path.join(dst, "src"))
    shutil.copytree(os.path.join(src_root, "tools", "wavefront"), os.path.join(dst, "tools", "wavefront"))

    # Add passive counters in c_wavefront_base.h, c_wavefront_c17_cold.c, c_wavefront_lower.c, wf_cc.c
    c17_path = os.path.join(dst, "src", "buster", "compiler", "c_wavefront_c17_cold.c")
    c17 = open(c17_path).read()
    hook_decl = (
        "static uint64_t g_wf5274_slow_entry = 0u;\n"
        "static uint64_t g_wf5274_warm_hit = 0u;\n"
        "static uint64_t g_wf5274_warm_miss = 0u;\n"
        "static uint64_t g_wf5274_full_cold = 0u;\n"
        "static uint64_t g_wf5274_full_indirect = 0u;\n"
        "static uint64_t g_wf5274_full_direct = 0u;\n"
    )
    inc_anchor = '#include "buster/compiler/c_wavefront_base.h"\n'
    iidx = c17.find(inc_anchor)
    if iidx < 0:
        raise RuntimeError(f"Could not find {inc_anchor} in {c17_path}")
    c17 = c17[: iidx + len(inc_anchor)] + hook_decl + c17[iidx + len(inc_anchor) :]
    anchor_full = "static WfVal wf_emit_call_full_cold(\n"
    idx = c17.find(anchor_full)
    if idx < 0:
        raise RuntimeError(f"Could not find {anchor_full} in {c17_path}")
    brace = c17.find("{\n", idx)
    c17 = (
        c17[: brace + 2]
        + "    g_wf5274_full_cold += 1u;\n"
        + "    if (is_indirect) { g_wf5274_full_indirect += 1u; } else { g_wf5274_full_direct += 1u; }\n"
        + c17[brace + 2 :]
    )
    open(c17_path, "w").write(c17)

    low_path = os.path.join(dst, "src", "buster", "compiler", "c_wavefront_lower.c")
    low = open(low_path).read()
    anchor_slow = "static WfExprOut wf_expr_call_slow_cold(\n"
    sidx = low.find(anchor_slow)
    if sidx < 0:
        raise RuntimeError(f"Could not find {anchor_slow} in {low_path}")
    sbrace = low.find("{\n", sidx)
    low = low[: sbrace + 2] + "    g_wf5274_slow_entry += 1u;\n" + low[sbrace + 2 :]
    if arm == "head":
        anchor_wr = "if (wr.cc == 0u)\n            {\n"
        widx = low.find(anchor_wr, sidx)
        if widx < 0:
            raise RuntimeError("Could not find wr.cc == 0u in head c_wavefront_lower.c")
        ins = "            if (wr.cc == 0u) { g_wf5274_warm_hit += 1u; } else { g_wf5274_warm_miss += 1u; }\n            "
        low = low[:widx] + ins + low[widx:]
    open(low_path, "w").write(low)

    wf_cc_path = os.path.join(dst, "tools", "wavefront", "wf_cc.c")
    wf_cc = open(wf_cc_path).read()
    # Print counters right before main returns (built with standard glibc entry, NOT -e wf_cc_start)
    ret_anchor = "_exit(0);"
    ridx = wf_cc.rfind(ret_anchor)
    if ridx < 0:
        raise RuntimeError(f"Could not find {ret_anchor} in {wf_cc_path}")
    prt = (
        'fprintf(stderr, "WF5274_OBS slow_entry=%llu warm_hit=%llu warm_miss=%llu full_cold=%llu full_direct=%llu full_indirect=%llu\\n",\n'
        '            (unsigned long long)g_wf5274_slow_entry,\n'
        '            (unsigned long long)g_wf5274_warm_hit,\n'
        '            (unsigned long long)g_wf5274_warm_miss,\n'
        '            (unsigned long long)g_wf5274_full_cold,\n'
        '            (unsigned long long)g_wf5274_full_direct,\n'
        '            (unsigned long long)g_wf5274_full_indirect);\n'
        '                    fflush(stderr);\n                    '
    )
    wf_cc = wf_cc[:ridx] + prt + wf_cc[ridx:]
    open(wf_cc_path, "w").write(wf_cc)

print("OBS_SRC_READY", OBS_ROOT)
