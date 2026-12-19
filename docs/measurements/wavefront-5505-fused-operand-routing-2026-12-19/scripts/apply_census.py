#!/usr/bin/env python3
import os, sys

work = os.path.expanduser("~/buster-fast-bench/5505-agy")
src = f"{work}/src_c1"

# 1. Patch c_wavefront_lower.c
lp = f"{src}/src/buster/compiler/c_wavefront_lower.c"
s = open(lp).read()

inc_anchor = "#define BUSTER_WF_ROLE_POSTFIX"
assert inc_anchor in s
# Put #include right after wf_bind_is_fast is visible — actually right before wf_eval_expr!
eval_anchor = "BUSTER_WF_HOT_BE_PM\nstatic WfExprOut wf_eval_expr(WfEngine* eng, uint32_t p, uint32_t d_osp)\n{"
assert s.count(eval_anchor) == 1
s = s.replace(
    eval_anchor,
    '#include "c5505_census.h"\n\n' + eval_anchor + "\n    const uint32_t c5505_p0 = p;\n    const uint32_t c5505_stk0 = eng->expr_stk_top;"
)

eval_ret = "        result = (WfExprOut){ .v = vtop, .next_p = p, .cc = (d_osp >> 12) & 15u };\n    }\n    return result;\n}"
assert s.count(eval_ret) == 1
s = s.replace(
    eval_ret,
    "        result = (WfExprOut){ .v = vtop, .next_p = p, .cc = (d_osp >> 12) & 15u };\n    }\n    c5505_on_eval_expr_done(eng, c5505_p0, result.next_p, c5505_stk0);\n    return result;\n}"
)

fb_anchor = "    uint32_t ctrl_st = UINT32_C(1) << 8; // (ctrl_sp << 8) | top_ctrl_bd; sentinel ctrl[0] eliminates csp>0 branches!\n\n    while (p < body_end)\n    {"
assert s.count(fb_anchor) == 1
s = s.replace(
    fb_anchor,
    "    uint32_t ctrl_st = UINT32_C(1) << 8;\n    c5505_on_func_body(kinds, p, body_end);\n\n    while (p < body_end)\n    {\n        g_c5505.stmt_total += 1u;"
)

fast_asg = "                        eng->mop_count = mc;\n                        p += 4u;\n                        goto wf_stmt_after;"
assert s.count(fast_asg) == 1
s = s.replace(
    fast_asg,
    "                        eng->mop_count = mc;\n                        g_c5505.stmt_ident_fast_assign += 1u;\n                        p += 4u;\n                        goto wf_stmt_after;"
)

stmt_eval = "        wf_stmt_expr:;\n            const uint32_t before = p;"
assert s.count(stmt_eval) == 1
s = s.replace(
    stmt_eval,
    "        wf_stmt_expr:;\n            g_c5505.stmt_ident_eval_expr += 1u;\n            const uint32_t before = p;"
)

if_w = "            _Static_assert(WF_TOK_KW_WHILE - WF_TOK_KW_IF == 2u, \"IF/WHILE bit-hack requires spacing 2\");"
assert s.count(if_w) == 1
s = s.replace(
    if_w,
    if_w + "\n            g_c5505.stmt_if_while += 1u;"
)

ret_eval = "                else\n                {\n                    const WfExprOut er = wf_eval_expr(eng, p, 0x40u);\n                    rv = er.v;\n                    p = er.next_p;\n                }"
assert s.count(ret_eval) == 1
s = s.replace(
    ret_eval,
    "                else\n                {\n                    g_c5505.stmt_return_eval += 1u;\n                    const WfExprOut er = wf_eval_expr(eng, p, 0x40u);\n                    rv = er.v;\n                    p = er.next_p;\n                }"
)

open(lp, "w").write(s)

# 2. Patch tools/wavefront/wf_cc.c to init dump and print census before _exit(0)
cp = f"{src}/tools/wavefront/wf_cc.c"
c = open(cp).read()
start_a = "static int wf_cc_main(int argc, char** argv)\n{"
assert c.count(start_a) == 1
c = c.replace(start_a, start_a + "\n    c5505_init_dump();")

exit_a = "                    _exit(0);\n                }\n            }\n        }\n    }\n    return result;\n}"
assert c.count(exit_a) == 1
c = c.replace(exit_a, "                    c5505_report();\n                    _exit(0);\n                }\n            }\n        }\n    }\n    return result;\n}")
open(cp, "w").write(c)
print("PATCHED_OK")
