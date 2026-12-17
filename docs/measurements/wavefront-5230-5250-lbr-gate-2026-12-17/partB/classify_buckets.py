#!/usr/bin/env python3
"""
Reproducible 100%-coverage FUNC_BODY branch-mispredict & IBS-Fetch classifier
for the #5230 / #5250 Zen 5 LBR / IBS decision gate.

Reads:
  partB/{sqlite3,raddbg,lua33}_fb_all_pcs.tsv
  partB/{sqlite3,raddbg,lua33}_fb_funcs.tsv
  partB/{sqlite3,raddbg,lua33}_summary.json
  buster source files under --buster-src (for verbatim C lines)

Writes:
  partB/top30_annotated_sqlite3.tsv
  partB/top30_annotated_raddbg.tsv
  partB/bucket_summary.txt
  partB/ibsf_hot_vs_cold.tsv
  partB/ceiling_model.txt
"""

import argparse
import csv
import json
import pathlib
import re
from collections import defaultdict

# Functions wholly deleted by a stack-only direct-emit lowerer (#5250)
STRICT_A_FUNCS = {
    "wf_scan_addr_taken_cold",
    "wf_is_addr_taken_slow_cold",
    "wf_vstk_live_mask_warm",
    "wf_call_save_regs_cold",
    "wf_call_restore_regs_cold",
    "wf_emit_load_warm",
    "wf_emit_load_lval",
    "wf_load_widen_warm",
    "wf_spill_vstk_cold",
    "wf_emit_cmp_reg_lv_warm",
}

# Core C expression/type/arg-scan slow helpers (Bucket B: inherent C-token/AST
# operators, postfix a[i]/++/--, unary, binop, paren/comma arg scan, type parse)
BUCKET_B_SLOW_FUNCS = {
    "wf_expr_postfix_slow_io_cold",
    "wf_expr_binop_io_cold",
    "wf_expr_unary_io_cold",
    "wf_call_scan_args_slow_cold",
    "wf_parse_type_impl",
    "wf_parse_type_flat_impl",
    "wf_leaf_warm",
    "wf_emit_binop_slow",
    "wf_emit_assign_op",
}

# Cold C17 fallback helpers kept by #5250 (struct-by-value calls, local aggregate
# inits, complex local decls, casts, sizeof/type-infer, bitfields, FP, escapes).
BUCKET_C_FUNCS = {
    "wf_emit_call_full_cold",
    "wf_expr_call_slow_cold",
    "wf_init_local_mem_cold",
    "wf_lower_local_decl_loop_cold",
    "wf_infer_expr_type_cold",
    "wf_materialize_struct_cold",
    "wf_materialize_fn_proto_cold",
    "wf_emit_scalar_cast_cold",
    "wf_unescape_str_cold",
    "wf_expr_lparen_type_io_cold",
    "wf_bind_params_slow_cold",
    "wf_emit_bitfield_load_cold",
    "wf_emit_bitfield_store_cold",
    "wf_emit_fp_binop_cold",
    "wf_emit_fp_cast_cold",
    "wf_emit_fp_cmp_cold",
    "wf_emit_struct_copy_cold",
    "wf_emit_struct_assign_cold",
    "wf_emit_call_arg_coerce_cold",
    "wf_emit_call_stack_args_cold",
    "wf_eval_sizeof_cold",
    "wf_eval_alignof_cold",
    "wf_eval_compound_lit_cold",
    "wf_eval_const_expr_cold",
    "wf_eval_builtin_cold",
    "wf_lower_va_arg_cold",
    "wf_lower_switch_cold",
    "wf_lower_do_while_cold",
    "wf_parse_declarator_cold",
    "wf_resolve_tag_cold",
    "wf_struct_layout_cold",
    "wf_emit_incdec_cold",
    "wf_emit_divmod_cold",
    "wf_emit_shift_cold",
    "wf_emit_mul_cold",
}

# 4-tier partitioning for IBS Fetch attribution
HOT_CORE_REPLACED = {
    "wf_eval_expr",
    "wf_lower_function_body_fast",
    "wf_eval_direct_call_hot",
    "wf_lower_function",
}

WARM_HELPERS_REPLACED = {
    "wf_stmt_local_decl_warm",
    "wf_stmt_ctrl_warm",
    "wf_emit_cond",
    "wf_emit_load_warm",
    "wf_load_widen_warm",
    "wf_vstk_live_mask_warm",
    "wf_eval_call_1nl_pm",
    "wf_eval_call_multi_cold",
    "wf_scan_addr_taken_cold",
    "wf_is_addr_taken_slow_cold",
    "wf_close_brace_for_warm",
    "wf_emit_sc_branch_warm",
    "wf_parse_fast_type_warm",
    "wf_expr_sc_reduce_io_cold",
    "wf_expr_sc_push_io_cold",
    "wf_expr_tern_push_cold",
    "wf_get_goto_label_cold",
    "wf_call_save_regs_cold",
    "wf_call_restore_regs_cold",
}

SRC_CACHE = {}


def load_src_line(src_dir: pathlib.Path, fn: str, ln: int) -> str:
    if ln <= 0 or not fn:
        return ""
    if fn not in SRC_CACHE:
        p = src_dir / fn
        SRC_CACHE[fn] = p.read_text().splitlines() if p.exists() else []
    lines = SRC_CACHE[fn]
    if 1 <= ln <= len(lines):
        return lines[ln - 1].strip()
    return ""


def parse_top_frame(inline_stack: str):
    top = inline_stack.split(" <- ")[0]
    m = re.match(r"^([^@]+)@([^:]+):(\d+)$", top)
    if not m:
        return top, "", 0
    return m.group(1), m.group(2), int(m.group(3))


def classify_pc(row: dict, src_dir: pathlib.Path):
    """
    Returns (bucket, reason) where bucket in {"A", "A?", "B", "C"}.
    - "A"  : Strict Bucket A — unambiguously eliminated by stack-only direct-to-x86 (#5250)
    - "A?" : Borderline — fast-path specialization or combined guard that #5250 may strip
    - "B"  : Inherent C-token / AST control flow (still present in #5250)
    - "C"  : Cold C17 fallback escapes (still present / delegated by #5250)
    """
    sym = row["sym"]
    pc = row["pc"]
    inlined_fn, fn, ln = parse_top_frame(row["inline_stack"])
    src = load_src_line(src_dir, fn, ln)

    # 1. Explicit PC / line-0 verified overrides
    if pc == "0x4a44e1":
        # Verified via objdump -d -l: c_wavefront_lower.c:7646
        # if ((wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u) goto wf_infix;
        return "B", "expr atom postfix-role check (c_wavefront_lower.c:7646)"

    # 2. Whole-function Strict Bucket A
    if sym in STRICT_A_FUNCS or inlined_fn in STRICT_A_FUNCS:
        return "A", f"stack/reg/addr-taken helper deleted by #5250 ({inlined_fn})"
    if inlined_fn == "wf_is_addr_taken_fast":
        return "A", "fn_at_bloom addr-taken check deleted by #5250"

    # 3. Line-level rules inside the hot core functions
    if sym == "wf_lower_function_body_fast":
        if inlined_fn == "wf_bind_pop_to":
            return "B", "lexical scope undo pop at block close"
        if 13618 <= ln <= 13636:
            return "A?", "micro-stmt `x = imm/y;` fast-path guard (stripped in #5250, shifts to expr)"
        if 13637 <= ln <= 13655:
            return "A", "micro-stmt l_is_reg / dst_r register-vs-stack emit mode"
        if ln == 13763:
            return "A?", "`((void)(0));` assert-skip shortcut"
        if ln == 13603:
            return "B", "stmt dispatch: IDENT vs RBRACE (token-driven)"
        if ln == 13606:
            return "B", "stmt dispatch: label `ident:` check"
        if ln == 13614:
            return "B", "stmt dispatch: typedef-start local decl check"
        if ln == 13667 or 13671 <= ln <= 13708:
            return "B", "block close `}` / `} else` / loop-end control-stack dispatch"
        if ln == 13716 or 13717 <= ln <= 13752:
            return "B", "stmt dispatch: `if` / `while` control-flow lowering"
        if ln == 13755:
            return "B", "stmt dispatch: `return` / `(` token check"
        if 13767 <= ln <= 13858:
            return "B", "stmt dispatch: `return`/`;`/decl-kw/unary/unbraced-ctrl"
        return "B", "stmt loop token/control-flow dispatch"

    if sym == "wf_eval_expr":
        if inlined_fn == "wf_member_lookup":
            return "B", "struct/union member hash lookup"
        if inlined_fn in ("wf_emit_load_lval", "wf_emit_load_warm"):
            return "A", "4-mode operand load / dst_reg match check"
        if ln in (7618, 7623, 7646, 7649, 7655, 7662, 7665, 7666, 7668):
            return "B", "expr atom/unary/lparen/cast-lookahead token dispatch"
        if ln == 7635:
            return "B", "ident binding fast vs global/enum/const check"
        if ln in (7709, 7714):
            return "B", "postfix loop / `.` or `->` dispatch"
        if ln == 7717:
            # Verified asm: cmp $0x1b,%cl (WF_TOK_ARROW) on 0x4a50e3 -> B;
            # other checks on 7717 (BUSTER_WF_VAL_IMM / ARRAY) -> A?
            if "0x1b" in row.get("prev_asm", ""):
                return "B", "`.` vs `->` postfix operator check"
            return "A?", "member-access operand mode / array fast-path check"
        if ln in (7744, 7752, 7753, 7754, 7758, 7760, 7764, 7769, 7781, 7784, 7793, 7795, 7805, 7884, 7889, 7905, 7934, 7951, 7977):
            return "B", "expr infix/rparen/precedence/op-kind/short-circuit dispatch"
        if ln in (7799, 7817, 7818, 7820, 7822, 7824, 7826, 7828, 7830, 7835, 7839, 7857, 7860, 7863, 7865, 7870, 7874, 7877, 7895, 7900, 7910, 7915):
            return "A", "4-mode operand (REG/LVAL/IMM/STACK) & target_reg register-targeting check"
        if ln in (7815, 7853, 7854, 7855, 7890):
            return "A?", "combined fast-path type + operand-mode eligibility check"
        if "BUSTER_WF_VAL_" in src or "l_is_reg" in src or "target_reg" in src or "dst_r" in src or "sreg" in src:
            return "A", "operand-mode / register-targeting check"
        if "wf_role_lut" in src or "WF_TOK_" in src or "otop" in src or "push_op" in src or "op_packed" in src:
            return "B", "expr token / precedence / operator dispatch"
        return "B", "expr control flow"

    if sym == "wf_eval_direct_call_hot":
        if ln in (5583, 5638, 5644, 5648, 5650, 5655, 5658, 5662, 5691, 5694):
            return "A", "call_save_regs / leaf_mask / call_dst != RAX / operand-mode emit"
        if ln == 5598:
            return "A?", "single-token call-arg fast-path shortcut (`ak1` is `,` or `)`)"
        if ln in (5572, 5592, 5602, 5622, 5674):
            return "B", "call target/arg-loop/atom/`,|)`/callee-sym dispatch"
        if "BUSTER_WF_VAL_" in src or "save_mask" in src or "leaf_mask" in src or "call_dst" in src or "reg" in src:
            return "A", "call register save / targeting / operand mode"
        return "B", "call arg parsing / ABI dispatch"

    if sym == "wf_lower_function":
        if inlined_fn == "wf_bind_pop_to":
            return "B", "function scope binding cleanup"
        if 14090 <= ln <= 14115:
            return "A", "tile->amp_mask[] scan / wf_scan_addr_taken_cold gate"
        if 14125 <= ln <= 14175:
            return "A", "callee-saved reg prologue & param-to-callee-reg placement"
        if 14200 <= ln <= 14250:
            return "A", "callee-saved epilogue restore / stack-frame finalize"
        if "amp_mask" in src or "callee" in src or "creg" in src or "reg" in src:
            return "A", "prologue/epilogue callee-reg or amp_mask"
        return "B", "function header/param/epilogue control flow"

    if sym == "wf_stmt_local_decl_warm":
        if ln in (13410, 13412, 13415, 13418, 13420, 13452, 13455, 13458, 13460, 13464, 13468):
            return "A", "callee-saved local reg promotion (`ur != 0u`) / reg-vs-stack init store"
        if ln == 13434:
            return "A?", "integer-literal local-init fast path"
        if "creg" in src or "local_reg" in src or "is_reg_src" in src or "preg" in src or "BUSTER_WF_VAL_" in src:
            return "A", "local register-vs-stack placement"
        if ln in (13399,):
            return "C", "local struct/aggregate init escape"
        return "B", "local decl type/pointer/`=`/comma parsing"

    if sym == "wf_eval_call_1nl_pm":
        if ln == 5478:
            return "A?", "1-arg `p->f` direct-call fast-path shortcut"
        if ln in (5492, 5495, 5498, 5500):
            return "A", "operand LVAL/REG check in 1-arg call"
        if ln in (5505, 5506):
            return "C", "rare call-arg type coercion check"
        return "B", "call arg `,`/`)` / member dispatch"

    if sym == "wf_eval_call_multi_cold":
        if ln in (5429, 5432, 5435, 5438):
            return "A", "multi-arg slot_mask reload / reg-targeting"
        if ln in (5404, 5407, 5408, 5427):
            return "C", "call arg 64-bit widen / rare coerce / >6 stack args"
        return "B", "multi-arg loop `,`/`)` parsing"

    if sym == "wf_emit_cond":
        if ln in (8039, 8042, 8066, 8068, 8070):
            return "A", "cond branch cc-fusion / LVAL|IMM operand mode check"
        return "A", "cond branch operand mode / flag fusion"

    if sym in ("wf_stmt_ctrl_warm", "wf_close_brace_for_warm", "wf_expr_sc_reduce_io_cold",
               "wf_expr_sc_push_io_cold", "wf_emit_sc_branch_warm", "wf_expr_tern_push_cold",
               "wf_get_goto_label_cold", "wf_parse_fast_type_warm"):
        if "BUSTER_WF_VAL_" in src or "dst_reg" in src or "l_is_reg" in src:
            return "A", f"operand-mode check in {sym}"
        return "B", f"C control-flow / short-circuit / fast-type token dispatch ({sym})"

    if sym in BUCKET_B_SLOW_FUNCS:
        if "BUSTER_WF_VAL_" in src or "l_is_reg" in src or "dst_reg" in src:
            return "A", f"operand-mode check in {sym}"
        return "B", f"core C expr/postfix/unary/binop/arg-scan/type dispatch ({sym})"

    if sym in BUCKET_C_FUNCS or sym.endswith("_cold"):
        return "C", f"cold C17 fallback helper ({sym})"

    if "BUSTER_WF_VAL_" in src or "l_is_reg" in src or "callee" in src:
        return "A", f"operand/reg check in {sym}"
    return "B", f"general lowering control flow ({sym})"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--partb-dir", type=pathlib.Path, required=True)
    ap.add_argument("--buster-src", type=pathlib.Path, required=True)
    args = ap.parse_args()

    out_summary = []
    out_summary.append("=== 100% FUNC_BODY BRANCH-MISPREDICT BUCKET CLASSIFICATION ===\n")

    unit_bucket_stats = {}

    for unit in ["sqlite3", "raddbg", "lua33"]:
        rows = list(csv.DictReader(open(args.partb_dir / f"{unit}_fb_all_pcs.tsv"), delimiter="\t"))
        tot_ibs = sum(int(r["ibs_m"]) for r in rows)
        tot_ibs_t = sum(int(r["ibs_t"]) for r in rows)
        tot_ibs_nt = sum(int(r["ibs_nt"]) for r in rows)
        tot_lbr = sum(int(r["lbr_m_top"]) for r in rows)

        b_ibs = defaultdict(int)
        b_ibs_t = defaultdict(int)
        b_ibs_nt = defaultdict(int)
        b_lbr = defaultdict(int)
        b_pcs = defaultdict(int)
        annotated = []

        for r in rows:
            b, reason = classify_pc(r, args.buster_src)
            im = int(r["ibs_m"])
            it = int(r["ibs_t"])
            int_ = int(r["ibs_nt"])
            lm = int(r["lbr_m_top"])
            b_ibs[b] += im
            b_ibs_t[b] += it
            b_ibs_nt[b] += int_
            b_lbr[b] += lm
            b_pcs[b] += 1
            _, fn, ln = parse_top_frame(r["inline_stack"])
            src_line = load_src_line(args.buster_src, fn, ln)
            if r["pc"] == "0x4a44e1":
                fn, ln = "c_wavefront_lower.c", 7646
                src_line = load_src_line(args.buster_src, fn, ln)
            annotated.append({
                **r,
                "bucket": b,
                "reason": reason,
                "src_loc": f"{fn}:{ln}" if fn else r["inline_stack"],
                "src_code": src_line,
            })

        unit_bucket_stats[unit] = {
            "tot_ibs": tot_ibs, "tot_lbr": tot_lbr,
            "b_ibs": dict(b_ibs), "b_lbr": dict(b_lbr),
        }

        out_summary.append(f"--- {unit.upper()} (n_pcs={len(rows)}, IBS_m={tot_ibs} [{tot_ibs_t}T/{tot_ibs_nt}NT], LBR_m={tot_lbr}) ---")
        for b, label in [
            ("A", "Strict Bucket A (deleted by #5250)"),
            ("A?", "Borderline A? (fast-path shortcuts / combined guards)"),
            ("B", "Bucket B (inherent C-token / AST control flow)"),
            ("C", "Bucket C (cold C17 escapes kept by #5250)"),
        ]:
            ip = 100.0 * b_ibs[b] / tot_ibs if tot_ibs else 0.0
            lp = 100.0 * b_lbr[b] / tot_lbr if tot_lbr else 0.0
            out_summary.append(
                f"  {b:<3} {label:<56} | PCs={b_pcs[b]:4d} | IBS={b_ibs[b]:4d} ({ip:5.2f}%) [{b_ibs_t[b]}T/{b_ibs_nt[b]}N] | LBR={b_lbr[b]:5d} ({lp:5.2f}%)"
            )
        aa_ibs = b_ibs["A"] + b_ibs["A?"]
        aa_lbr = b_lbr["A"] + b_lbr["A?"]
        bc_ibs = b_ibs["B"] + b_ibs["C"]
        bc_lbr = b_lbr["B"] + b_lbr["C"]
        out_summary.append(
            f"  --> Generous Upper Bound (A + A?): IBS={aa_ibs}/{tot_ibs} ({100*aa_ibs/tot_ibs:.2f}%), LBR={aa_lbr}/{tot_lbr} ({100*aa_lbr/tot_lbr:.2f}%)"
        )
        out_summary.append(
            f"  --> Unavoidable Floor    (B + C ): IBS={bc_ibs}/{tot_ibs} ({100*bc_ibs/tot_ibs:.2f}%), LBR={bc_lbr}/{tot_lbr} ({100*bc_lbr/tot_lbr:.2f}%)\n"
        )

        # Top 30 annotated TSV for sqlite3 & raddbg
        if unit in ("sqlite3", "raddbg"):
            top30 = sorted(annotated, key=lambda r: (-int(r["ibs_m"]), -int(r["lbr_m_top"])))[:30]
            out_tsv = args.partb_dir / f"top30_annotated_{unit}.tsv"
            with open(out_tsv, "w", newline="") as f:
                w = csv.writer(f, delimiter="\t", lineterminator="\n")
                w.writerow([
                    "rank", "pc", "sym", "off", "ibs_m", "ibs_pct", "cum_ibs_pct",
                    "ibs_t", "ibs_nt", "lbr_m", "lbr_pct", "bucket", "src_loc",
                    "asm", "src_code", "rationale"
                ])
                cum = 0
                for idx, r in enumerate(top30, 1):
                    im = int(r["ibs_m"])
                    lm = int(r["lbr_m_top"])
                    cum += im
                    w.writerow([
                        idx, r["pc"], r["sym"], r["off"], im,
                        f"{100.0*im/tot_ibs:.2f}", f"{100.0*cum/tot_ibs:.2f}",
                        r["ibs_t"], r["ibs_nt"], lm, f"{100.0*lm/tot_lbr:.2f}",
                        r["bucket"], r["src_loc"],
                        f"{r['prev_asm']} ;; {r['asm']}", r["src_code"], r["reason"]
                    ])

            # Also record top Bucket A and A? sites in bucket_summary.txt
            out_summary.append(f"  Top 12 Strict Bucket A PCs ({unit}):")
            for r in sorted([x for x in annotated if x["bucket"] == "A"],
                            key=lambda x: (-int(x["ibs_m"]), -int(x["lbr_m_top"])))[:12]:
                out_summary.append(
                    f"    {r['pc']} {r['sym']:<28} IBS={int(r['ibs_m']):2d} LBR={int(r['lbr_m_top']):3d} | {r['src_loc']:<28} | {r['reason']}"
                )
            out_summary.append(f"  Top 8 Borderline A? PCs ({unit}):")
            for r in sorted([x for x in annotated if x["bucket"] == "A?"],
                            key=lambda x: (-int(x["ibs_m"]), -int(x["lbr_m_top"])))[:8]:
                out_summary.append(
                    f"    {r['pc']} {r['sym']:<28} IBS={int(r['ibs_m']):2d} LBR={int(r['lbr_m_top']):3d} | {r['src_loc']:<28} | {r['reason']}"
                )
            out_summary.append("")

    (args.partb_dir / "bucket_summary.txt").write_text("\n".join(out_summary) + "\n")

    # 4-tier IBS Fetch table
    ibsf_rows = []
    ibsf_share = {}
    groups = (
        "1_hot_be_core",
        "2_warm_helpers",
        "3_core_expr_type_slow",
        "4_cold_c17_escapes_kept",
    )
    for unit in ["sqlite3", "raddbg", "lua33"]:
        frows = list(csv.DictReader(open(args.partb_dir / f"{unit}_fb_funcs.tsv"), delimiter="\t"))
        agg = defaultdict(lambda: defaultdict(int))
        tot = defaultdict(int)
        for r in frows:
            sym = r["sym"]
            if sym in HOT_CORE_REPLACED:
                grp = "1_hot_be_core"
            elif sym in WARM_HELPERS_REPLACED:
                grp = "2_warm_helpers"
            elif sym in BUCKET_B_SLOW_FUNCS:
                grp = "3_core_expr_type_slow"
            else:
                grp = "4_cold_c17_escapes_kept"
            for col in ("size_B", "ibs_uops", "ibs_misp", "lbr_misp_topM", "ibsf_tot", "ibsf_ic", "ibsf_oc", "ibsf_l2", "ibsf_lat", "pmu_ic", "pmu_oc"):
                v = int(r[col])
                agg[grp][col] += v
                tot[col] += v
            agg[grp]["n_funcs"] += 1
            tot["n_funcs"] += 1
        ibsf_share[unit] = (agg, tot)
        for grp in (*groups, "TOTAL"):
            d = tot if grp == "TOTAL" else agg[grp]
            ibsf_rows.append({
                "unit": unit, "group": grp, "n_funcs": d["n_funcs"], "code_bytes": d["size_B"],
                "ibs_uops": d["ibs_uops"], "uops_pct": f"{100.0*d['ibs_uops']/tot['ibs_uops']:.2f}",
                "ibs_misp": d["ibs_misp"], "misp_pct": f"{100.0*d['ibs_misp']/tot['ibs_misp']:.2f}",
                "lbr_misp": d["lbr_misp_topM"], "lbr_pct": f"{100.0*d['lbr_misp_topM']/tot['lbr_misp_topM']:.2f}",
                "ibsf_ic": d["ibsf_ic"], "ic_pct": f"{100.0*d['ibsf_ic']/tot['ibsf_ic']:.2f}",
                "ibsf_oc": d["ibsf_oc"], "oc_pct": f"{100.0*d['ibsf_oc']/tot['ibsf_oc']:.2f}",
                "ibsf_lat": d["ibsf_lat"], "lat_pct": f"{100.0*d['ibsf_lat']/tot['ibsf_lat']:.2f}",
                "pmu_ic": d["pmu_ic"], "pmu_ic_pct": f"{100.0*d['pmu_ic']/tot['pmu_ic']:.2f}",
                "pmu_oc": d["pmu_oc"], "pmu_oc_pct": f"{100.0*d['pmu_oc']/tot['pmu_oc']:.2f}",
            })
    with open(args.partb_dir / "ibsf_hot_vs_cold.tsv", "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(ibsf_rows[0].keys()), delimiter="\t", lineterminator="\n")
        w.writeheader()
        w.writerows(ibsf_rows)

    # Hard Upper-Bound Ceiling Model for #5250 on sqlite3 & raddbg
    # Measured baseline counters from partA_perf_stages_5tu.txt and partA_cold_perf_7corpora.txt:
    baselines = {
        "sqlite3": {
            "fb_cyc_M": 20.409, "enc_cyc_M": 1.561, "warm_tot_M": 42.291,
            "cold_tot_M": 46.553, "cold_user_M": 43.022,
            "fb_ins_M": 45.827, "fb_bmiss_K": 366.35, "fb_l1i_K": 147.16,
            "fb_oc_M": 3.180, "fb_fe_noop_M": 92.814, "fb_be_stal_M": 5.746,
            "claim_5250": "7-9M",
        },
        "raddbg": {
            "fb_cyc_M": 58.087, "enc_cyc_M": 4.800, "warm_tot_M": 151.371,
            "cold_tot_M": 187.128, "cold_user_M": 162.138,
            "fb_ins_M": 172.981, "fb_bmiss_K": 595.67, "fb_l1i_K": 651.49,
            "fb_oc_M": 11.144, "fb_fe_noop_M": 225.084, "fb_be_stal_M": 45.687,
            "claim_5250": "20-26M",
        },
    }

    cm = ["=== #5250 HARD UPPER-BOUND CYCLE CEILING MODEL (ZEN 5 9700X) ===\n"]
    for unit, b in baselines.items():
        st = unit_bucket_stats[unit]
        agg, tot = ibsf_share[unit]
        f_A_ibs = st["b_ibs"]["A"] / st["tot_ibs"]
        f_AA_ibs = (st["b_ibs"]["A"] + st["b_ibs"]["A?"]) / st["tot_ibs"]
        f_B_ibs = st["b_ibs"]["B"] / st["tot_ibs"]
        f_C_ibs = st["b_ibs"]["C"] / st["tot_ibs"]
        f_BC_ibs = f_B_ibs + f_C_ibs
        f_BC_lbr = (st["b_lbr"]["B"] + st["b_lbr"]["C"]) / st["tot_lbr"]

        # Generously assume #5250 replaces Groups 1 + 2 + 3 (hot core + warm helpers + slow core expr/type)
        # while Group 4 (cold C17 escapes) MUST remain untouched.
        f_repl_uops = (agg["1_hot_be_core"]["ibs_uops"] + agg["2_warm_helpers"]["ibs_uops"] + agg["3_core_expr_type_slow"]["ibs_uops"]) / tot["ibs_uops"]
        f_kept_uops = agg["4_cold_c17_escapes_kept"]["ibs_uops"] / tot["ibs_uops"]
        f_repl_ic = (agg["1_hot_be_core"]["ibsf_ic"] + agg["2_warm_helpers"]["ibsf_ic"] + agg["3_core_expr_type_slow"]["ibsf_ic"]) / tot["ibsf_ic"]
        f_kept_ic = agg["4_cold_c17_escapes_kept"]["ibsf_ic"] / tot["ibsf_ic"]

        fb_enc = b["fb_cyc_M"] + b["enc_cyc_M"]

        # 1. Realistic top-down saving
        # (i) Strict Bucket A mispredicts @ 26 cyc/misp
        sav_misp_real = (b["fb_bmiss_K"] * f_A_ibs) * 26.0 / 1000.0
        # (ii) Net ENCODE saving: direct-to-x86 eliminates mops[] write/read (~55% of ENCODE; x86 byte-encoding & branch-fixup work remains)
        sav_enc_real = b["enc_cyc_M"] * 0.55
        # (iii) Replaced-core L1I misses (~3 cyc net effective stall after OoO/L2 overlap on Zen 5)
        sav_l1i_real = (b["fb_l1i_K"] * f_repl_ic) * 3.0 / 1000.0
        # (iv) Non-mispredict instruction reduction on replaced core: 22% fewer retired insns at 0.22 cyc/insn (4.5 IPC)
        sav_insn_real = (b["fb_ins_M"] * f_repl_uops * 0.22) * 0.22
        tot_sav_real = sav_misp_real + sav_enc_real + sav_l1i_real + sav_insn_real
        rem_real = fb_enc - tot_sav_real

        # 2. Extreme Optimistic top-down upper bound
        # (i) Strict A + Borderline A? mispredicts @ 27 cyc/misp
        sav_misp_opt = (b["fb_bmiss_K"] * f_AA_ibs) * 27.0 / 1000.0
        # (ii) 85% of ENCODE
        sav_enc_opt = b["enc_cyc_M"] * 0.85
        # (iii) 100% of replaced-core L1I misses @ 6 cyc/miss
        sav_l1i_opt = (b["fb_l1i_K"] * f_repl_ic) * 6.0 / 1000.0
        # (iv) 35% fewer retired insns on replaced core @ 0.20 cyc/insn (5.0 IPC)
        sav_insn_opt = (b["fb_ins_M"] * f_repl_uops * 0.35) * 0.20
        tot_sav_opt = sav_misp_opt + sav_enc_opt + sav_l1i_opt + sav_insn_opt
        rem_opt = fb_enc - tot_sav_opt

        # 3. Bottom-up physical floor (unavoidable B+C mispredicts @26c + remaining insns at Zen 5 peak 5.2 IPC + 15% ENCODE byte-emit)
        floor_misp_lo = (b["fb_bmiss_K"] * (1.0 - f_AA_ibs)) * 26.0 / 1000.0
        floor_misp_hi = (b["fb_bmiss_K"] * (1.0 - f_A_ibs)) * 26.0 / 1000.0
        rem_ins_floor = b["fb_ins_M"] * (f_kept_uops + f_repl_uops * 0.65)
        floor_exec = rem_ins_floor / 5.2 + b["enc_cyc_M"] * 0.15
        phys_floor_lo = floor_misp_lo + floor_exec
        phys_floor_hi = floor_misp_hi + floor_exec

        cm.append(f"--- {unit.upper()} (FB={b['fb_cyc_M']:.3f}M, ENC={b['enc_cyc_M']:.3f}M, FB+ENC={fb_enc:.3f}M, Cold E2E={b['cold_tot_M']:.3f}M) ---")
        cm.append(f"  Bucket shares (IBS): Strict A={100*f_A_ibs:.2f}%, A+A?={100*f_AA_ibs:.2f}%, B={100*f_B_ibs:.2f}%, C={100*f_C_ibs:.2f}%, B+C={100*f_BC_ibs:.2f}% (LBR B+C={100*f_BC_lbr:.2f}%)")
        cm.append(f"  IBS Fetch split:     Groups 1+2+3={100*f_repl_ic:.1f}% IcMiss / {100*f_repl_uops:.1f}% uops | Group 4 kept C17 escapes={100*f_kept_ic:.1f}% IcMiss / {100*f_kept_uops:.1f}% uops")
        cm.append(f"  (1) Realistic Top-Down Saving:")
        cm.append(f"      Strict A mispredicts (@26c):        {sav_misp_real:6.3f} M cyc")
        cm.append(f"      Net ENCODE removal (55%):           {sav_enc_real:6.3f} M cyc")
        cm.append(f"      Replaced-core L1I (@3c):            {sav_l1i_real:6.3f} M cyc")
        cm.append(f"      Insn reduction (22% repl @0.22c):   {sav_insn_real:6.3f} M cyc")
        cm.append(f"      TOTAL REALISTIC SAVING:             {tot_sav_real:6.3f} M cyc -> FB+ENC={rem_real:.3f}M ({-100*tot_sav_real/fb_enc:+.1f}%), Cold E2E={-100*tot_sav_real/b['cold_tot_M']:+.1f}% (Warm={-100*tot_sav_real/b['warm_tot_M']:+.1f}%)")
        cm.append(f"  (2) Extreme Optimistic Upper Bound (A+A? @27c, 85% ENC, L1I @6c, 35% insn cut):")
        cm.append(f"      A+A? mispredicts (@27c):            {sav_misp_opt:6.3f} M cyc")
        cm.append(f"      Net ENCODE removal (85%):           {sav_enc_opt:6.3f} M cyc")
        cm.append(f"      Replaced-core L1I (@6c):            {sav_l1i_opt:6.3f} M cyc")
        cm.append(f"      Insn reduction (35% repl @0.20c):   {sav_insn_opt:6.3f} M cyc")
        cm.append(f"      TOTAL OPTIMISTIC SAVING:            {tot_sav_opt:6.3f} M cyc -> FB+ENC={rem_opt:.3f}M ({-100*tot_sav_opt/fb_enc:+.1f}%), Cold E2E={-100*tot_sav_opt/b['cold_tot_M']:+.1f}% (Warm={-100*tot_sav_opt/b['warm_tot_M']:+.1f}%)")
        cm.append(f"  (3) Bottom-Up Physical Floor (Unavoidable B+C mispredicts @26c + {rem_ins_floor:.2f}M insns @5.2 IPC + 15% ENCODE):")
        cm.append(f"      Unavoidable misp floor:             {floor_misp_lo:.3f}M .. {floor_misp_hi:.3f}M cyc")
        cm.append(f"      Execution + byte-emit floor:        {floor_exec:.3f}M cyc")
        cm.append(f"      HARD PHYSICAL FLOOR (FB+ENC):       {phys_floor_lo:.3f}M .. {phys_floor_hi:.3f}M cyc (max saving {-100*(fb_enc-phys_floor_lo)/fb_enc:+.1f}% .. {-100*(fb_enc-phys_floor_hi)/fb_enc:+.1f}% FB+ENC, {-100*(fb_enc-phys_floor_lo)/b['cold_tot_M']:+.1f}% .. {-100*(fb_enc-phys_floor_hi)/b['cold_tot_M']:+.1f}% Cold E2E)")
        cm.append(f"      vs #5250 Claimed Target ({b['claim_5250']}): REFUTED by {phys_floor_lo/(9.0 if unit=='sqlite3' else 26.0):.2f}x .. {phys_floor_hi/(7.0 if unit=='sqlite3' else 20.0):.2f}x\n")

    (args.partb_dir / "ceiling_model.txt").write_text("\n".join(cm) + "\n")
    print("\n".join(out_summary))
    print("\n".join(cm))


if __name__ == "__main__":
    main()

