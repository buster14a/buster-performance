#!/usr/bin/env python3
"""Offline verification of RESULT-5: strict-0C design space beyond RESULT-3 and RESULT-4 (buster#4961).

Scope of verification (transparent provenance):
  - Directly parsed from pinned buster-performance@2b8f858eda files on disk (M)/(C):
      * design/count/budget.py (authoritative 9-stage baseline, exact jumps/names/given/s1/s2/ops)
      * profile-9700x/final-branch/{sqlite3,raddbg}.txt (9 shared >=1% functions, rank 98+ tail)
      * profile-9700x/stalls-by-function.txt (eval_expr L3 load counts)
      * design/leave/early-9700x.{slow,sums}.txt (both cycle profiles + mispredict split + 12/13 helper categories)
      * design/results-9700x/first-{sqlite3,raddbg}.txt (marks, chain, kernels+ranks+split+press, ctrl, rare stmts, OPENI, local uses)
      * design/results-2-9700x/{medians,whole-functions}.txt (measured handover deltas, clean/dirty stmt & fn shares)
  - Explicitly marked modeled/assumed parameters (A) grounded in measured Zen 5 rates:
      * Design W+V / W+V+H Pass-1 syntax/work retention, Pass-2 optimistic rate (6.9 c/t) & L1I lines
      * Design H-Stmt switch glue & L1I ping-pong
      * Full-Coverage Zero-Handover Batch replacement kernel/tail/parity rates (explicitly itemized ops x cyc)
      * Residual unshipped 9-stage composite bounds (excluding shipped #5486/#5490/#6496/#6504/IPRA & refuted #5687)

Sign convention matches design/whole.md, RESULT-3, RESULT-4, and prompts/refute.md:
  negative cycle deltas (-X.XX M, -X.XX%) = cycles SAVED (faster compile time)
  positive cycle deltas (+X.XX M, +X.XX%) = added cost or regression (slower)
"""

from __future__ import annotations

import pathlib
import re
import sys

HERE = pathlib.Path(__file__).resolve().parent
MEAS = HERE.parent.parent  # docs/measurements/
DEC29 = MEAS / "wavefront-0c-after-6826-4961-2026-12-29" / "profile-9700x"
RES1 = HERE / "results-9700x"
RES2 = HERE / "results-2-9700x"
LEAVE = HERE / "leave"


def load_budget() -> tuple[dict[str, dict[str, object]], dict[str, dict[str, float]]]:
    """Load authoritative stage baselines and exact derived rows directly from design/count/budget.py."""
    txt = (HERE / "count" / "budget.py").read_text()
    m = re.search(r"^(V,S,ME=.*?)\nfor p,d in P\.items\(\):", txt, re.M | re.S)
    assert m, "Failed to locate constants and P dict in budget.py"
    ns: dict[str, object] = {}
    exec(m.group(1), ns)
    P = ns["P"]  # type: ignore[assignment]
    scalar = ns["scalar"]  # type: ignore[assignment]
    looks = ns["looks"]  # type: ignore[assignment]
    V, S, ME, B, I9, M9 = ns["V"], ns["S"], ns["ME"], ns["B"], ns["I9"], ns["M9"]
    MEASURED = ns["MEASURED"]

    derived: dict[str, dict[str, float]] = {}
    for p, short in (("sqlite3.c", "sqlite3"), ("raddbg_main.c", "raddbg")):
        d = P[p]
        n = d["body"] / 1000.0
        i, m_k, c = d["bodies"]
        other = (d["predicted"] * n - i * I9) * S
        w = c - scalar(i, m_k) - other
        f = (d["helper"][0] + d["esc"] * 0.03, d["helper"][1] + 0.3 * d["esc"])
        l1i = d["chunks"] * 860 * 8 / 1e6
        merge = d["mops"] * 0.0234 * I9 * V
        fixed = (d["serial"][0] - d["today"][0], d["serial"][1] - d["today"][1])
        g = (d["given"][0] * 3 + d["given"][1] * 0.06, d["given"][1] * 0.2)
        C_given = scalar(*g)
        C_marks = looks(d["marks"], n)
        C_chain = looks(d["chain"], n) + merge + l1i
        C_names = scalar(d["names"][0] * n, d["names"][1] * n) + looks(d["places"], n)
        C_fixed = scalar(*fixed)
        C_ops = scalar(*f)
        C_walk = 1.08 * n * I9 * V + scalar((d["walk"][0] - 1.08) * n, d["walk"][1] * n)
        C_bulk = d["bulk"][0] * n * I9 * B + d["bulk"][1] * n * M9 * ME
        C_today = scalar(*d["today"])
        C_decl = looks(d["decl"], n) + d["leave"] * C_today
        ww = w * ((d["names"][0] + d["walk"][0] - 1.08) * n + d["serial"][0] + f[0]) / i
        s1 = c - other - ww - (C_given + C_marks + C_chain + C_names + C_fixed + C_ops + C_walk + C_today)
        s2 = (C_walk - C_bulk) + (C_today - C_decl)
        dec = scalar(d["init"][1], d["init"][2])
        derived[short] = {
            "misp_k_budget": m_k * M9,
            "misp_m_budget": m_k * M9 * ME,
            "other_stages": other,
            "C_given": C_given,
            "C_names": C_names,
            "C_bulk": C_bulk,
            "C_ops": C_ops,
            "s1": s1,
            "s2": s2,
            "dec": dec,
            "measured_first": MEASURED[p]["first"],
            "measured_leave": MEASURED[p]["leave"],
            "measured_lists": MEASURED[p]["lists"],
            "esc_k": d["esc"],
        }
    return P, derived  # type: ignore[return-value]


def load_final_branch(corpus: str, total_mcyc: float) -> tuple[float, float, dict[str, float]]:
    """Parse user %, kernel %, and per-function M-cycle table from final-branch/*.txt."""
    text = (DEC29 / "final-branch" / f"{corpus}.txt").read_text()
    m_hdr = re.search(r"^user\s+([0-9.]+)%\s+kernel\s+([0-9.]+)%", text, re.M)
    assert m_hdr, f"Missing user/kernel header in final-branch/{corpus}.txt"
    user_pct = float(m_hdr.group(1))
    kern_pct = float(m_hdr.group(2))
    fns: dict[str, float] = {}
    for line in text.splitlines():
        m = re.match(r"^U\s+([0-9.]+)%\s+(\S+)", line)
        if m:
            fns[m.group(2)] = float(m.group(1)) / 100.0 * total_mcyc
    return user_pct, kern_pct, fns


def load_early_section(path: pathlib.Path, tag: str) -> dict[str, dict[str, float]]:
    """Parse a named section ('slow', 'cyc', or 'mis') from early-9700x.{slow,sums}.txt."""
    text = path.read_text()
    out: dict[str, dict[str, float]] = {}
    cur: str | None = None
    for line in text.splitlines():
        m = re.match(
            rf"^## (sqlite3|raddbg) {re.escape(tag)}: ([0-9.]+) M in all, ([0-9.]+) M in bodies",
            line,
        )
        if m:
            cur = m.group(1)
            out[cur] = {
                "all": float(m.group(2)),
                "bodies": float(m.group(3)),
                "helper_cats": 0.0,
            }
            continue
        if cur is not None:
            m2 = re.match(r"^\s+([0-9.]+) M\s+\d+\s+(.+?)\s*$", line)
            if m2:
                name = m2.group(2)
                out[cur][name] = float(m2.group(1))
                if name not in ("walk (replaced)", "serial (stays)", "encoder"):
                    out[cur]["helper_cats"] += 1.0
            elif line.startswith("## ") or line.startswith("==>") or line.startswith(" Performance"):
                cur = None
    assert "sqlite3" in out and "raddbg" in out, f"Missing {tag} in {path}"
    return out


def load_first_9700x() -> dict[str, dict[str, float]]:
    """Parse no-handover 9700X rates and C17 frequencies from results-9700x/first-*.txt."""
    out: dict[str, dict[str, float]] = {}
    for c in ("sqlite3", "raddbg"):
        text = (RES1 / f"first-{c}.txt").read_text()
        m_ranks = re.search(r"ranks\s+[0-9.]+ instr/token\s+[0-9.]+ mispredicts/Ktoken\s+([0-9.]+) cycles/token", text)
        m_split = re.search(r"split\s+[0-9.]+ instr/token\s+[0-9.]+ mispredicts/Ktoken\s+([0-9.]+) cycles/token", text)
        m_kern = re.search(r"kernels\s+[0-9.]+ instr/token\s+[0-9.]+ mispredicts/Ktoken\s+([0-9.]+) cycles/token", text)
        m_press = re.search(r"press\s+[0-9.]+ instr/token\s+[0-9.]+ mispredicts/Ktoken\s+([0-9.]+) cycles/token", text)
        m_marks = re.search(
            r"marks\s+([0-9.]+) instr/token\s+([0-9.]+) mis/Ktoken\s+([0-9.]+) cycles/token here;\s+(\d+) lists,\s+(\d+) statements by the plain walk",
            text,
        )
        m_chain = re.search(
            r"all of the chain, leaves and calls too:\s+([0-9.]+) instr/token,\s+([0-9.]+) mispredicts/Ktoken,\s+([0-9.]+) cycles/token",
            text,
        )
        m_with = re.search(
            r"WITH THE MARKS:\s+([0-9.]+) instr/token,\s+([0-9.]+) mispredicts/Ktoken,\s+([0-9.]+) cycles/token",
            text,
        )
        m_slots = re.search(
            r"slots and scopes of the values\s+[0-9.]+ instr/token\s+[0-9.]+ mis/Ktoken\s+([0-9.]+) cycles/token here;\s+(\d+) uses of names that a local has,\s+(\d+) of them not the last one",
            text,
        )
        m_ctrl = re.search(
            r"control in bulk \(with events\)\s+([0-9.]+) instr/token\s+([0-9.]+) mis/Ktoken,\s+([0-9.]+) cycles/token",
            text,
        )
        m_openi = re.search(r"OPENI\s+(\d+)\s+INITC\s+(\d+)", text)
        assert all([m_ranks, m_split, m_kern, m_press, m_marks, m_chain, m_with, m_slots, m_ctrl, m_openi]), f"Missing fields in first-{c}.txt"
        p2_anchor = float(m_ranks.group(1)) + float(m_split.group(1)) + float(m_kern.group(1)) + float(m_press.group(1))
        out[c] = {
            "p2_anchor_cyc": p2_anchor,  # kernels + ranks + split + press (without stream, rounds, leaves, calls)
            "marks_cyc": float(m_marks.group(3)),
            "rare_decl_stmts": float(m_marks.group(5)),
            "chain_cyc": float(m_chain.group(3)),
            "with_marks_cyc": float(m_with.group(3)),
            "slots_cyc": float(m_slots.group(1)),
            "local_uses": float(m_slots.group(2)),
            "local_non_last": float(m_slots.group(3)),
            "ctrl_cyc": float(m_ctrl.group(3)),
            "openi": float(m_openi.group(1)),
            "initc": float(m_openi.group(2)),
        }
    return out


def load_medians() -> dict[str, dict[str, float]]:
    """Parse results-2-9700x/medians.txt chain without/with handover."""
    text = (RES2 / "medians.txt").read_text()
    out: dict[str, dict[str, float]] = {}
    for c in ("sqlite3", "raddbg"):
        m_wo = re.search(
            rf"^{c} without the handover:\s+([0-9.]+) instr,\s+([0-9.]+) mis/K,\s+([0-9.]+) cycles a token",
            text,
            re.M,
        )
        m_wi = re.search(
            rf"^{c} with the handover:\s+([0-9.]+) instr,\s+([0-9.]+) mis/K,\s+([0-9.]+) cycles a token",
            text,
            re.M,
        )
        assert m_wo and m_wi, f"Missing medians lines for {c}"
        out[c] = {
            "wo_cyc": float(m_wo.group(3)),
            "wi_cyc": float(m_wi.group(3)),
        }
    return out


def load_whole_functions() -> dict[str, dict[str, int]]:
    """Parse clean vs dirty statement & function token counts from whole-functions.txt."""
    text = (RES2 / "whole-functions.txt").read_text()
    out: dict[str, dict[str, int]] = {}
    for c in ("sqlite3", "raddbg"):
        m_sec = re.search(rf"^== {c}\n(.*?)(?=^== |\Z)", text, re.M | re.S)
        assert m_sec, f"Missing section == {c} in whole-functions.txt"
        sec = m_sec.group(1)
        m_tok = re.search(
            r"tokens:\s+(\d+) in statements without an operator that left,\s+(\d+) in those with one;\s+(\d+) in functions without one",
            sec,
        )
        m_st = re.search(
            r"their statements of every sort:\s+(\d+), the same \d+ \([^)]+\); with operators that left (\d+)",
            sec,
        )
        assert m_tok and m_st, f"Missing token/stmt counts for {c}"
        out[c] = {
            "clean_stmt_toks": int(m_tok.group(1)),
            "dirty_stmt_toks": int(m_tok.group(2)),
            "clean_fn_toks": int(m_tok.group(3)),
            "all_stmts": int(m_st.group(1)),
            "dirty_stmts": int(m_st.group(2)),
        }
    return out


def load_stalls_l3_eval_expr() -> dict[str, float]:
    """Parse eval_expr L3 load counts (K) from stalls-by-function.txt."""
    text = (DEC29 / "stalls-by-function.txt").read_text()
    out: dict[str, float] = {}
    for c in ("sqlite3", "raddbg"):
        m_sec = re.search(rf"^{c}:.*?\neval_expr\s+[0-9.]+\s+([0-9.]+)", text, re.M | re.S)
        assert m_sec, f"Missing eval_expr in stalls-by-function.txt for {c}"
        out[c] = float(m_sec.group(1))
    return out


def main() -> int:
    P, B = load_budget()
    early_slow = load_early_section(LEAVE / "early-9700x.slow.txt", "slow")
    early_sums_cyc = load_early_section(LEAVE / "early-9700x.sums.txt", "cyc")
    early_mis = load_early_section(LEAVE / "early-9700x.sums.txt", "mis")
    first1 = load_first_9700x()
    medians = load_medians()
    wf = load_whole_functions()
    l3_eval = load_stalls_l3_eval_expr()

    # Verify exact helper category counts: 12 on sqlite3, 13 on raddbg (adds vectors)
    assert int(early_slow["sqlite3"]["helper_cats"]) == 12
    assert int(early_slow["raddbg"]["helper_cats"]) == 13
    assert abs(first1["sqlite3"]["p2_anchor_cyc"] - 9.30) < 0.015
    assert abs(first1["raddbg"]["p2_anchor_cyc"] - 8.62) < 0.015

    # ------------------------------------------------------------------
    # 1. Authoritative 9-stage baseline (whole.md §4 / budget.py)
    # ------------------------------------------------------------------
    totals: dict[str, float] = {}
    targets: dict[str, float] = {}
    fe_totals: dict[str, float] = {}
    body_toks: dict[str, float] = {}
    for key, short in (("sqlite3.c", "sqlite3"), ("raddbg_main.c", "raddbg")):
        d = P[key]
        rows = d["rows"]  # type: ignore[index]
        fe = sum(rows[k][2] for k in ("lexer", "names", "directives", "macro expansion", "declarations"))
        kern = d["kernel"][0]  # type: ignore[index]
        bodies = d["bodies"][2]  # type: ignore[index]
        enc = rows["encoder and object"][2]
        rest = rows["rest"][2]
        tot = kern + fe + bodies + enc + rest
        totals[short] = tot
        targets[short] = 0.10 * tot
        fe_totals[short] = fe
        body_toks[short] = float(d["body"]) / 1000.0  # M body tokens

        # Cross-check RESULT-2 medians handover delta against budget.py MEASURED['leave']
        med_delta = (medians[short]["wi_cyc"] - medians[short]["wo_cyc"]) * body_toks[short]
        assert abs(med_delta - B[short]["measured_leave"]) < 0.05, f"Handover mismatch on {short}"

    assert abs(totals["sqlite3"] - 47.2) < 1e-9
    assert abs(totals["raddbg"] - 187.8) < 1e-9
    assert abs(fe_totals["sqlite3"] - 19.7) < 1e-9
    assert abs(fe_totals["raddbg"] - 87.3) < 1e-9

    # replay/RESULTS.md exact measured split: pred_m = bodies - work_m (10.9 M sq, 22.6 M rad);
    # effective replay mispredict price = pred_m / misp_k (37.20 c/misp sq, 39.58 c/misp rad).
    replay = {
        "sqlite3": {
            "bodies": 21.6,
            "misp_k": 293.0,
            "pred_m": 10.9,
            "work_m": 10.7,
            "eff_price": 10.9 / 0.293,
            "ins_per_tok": 95.0,
            "cyc_per_tok": 19.5,
        },
        "raddbg": {
            "bodies": 66.3,
            "misp_k": 571.0,
            "pred_m": 22.6,
            "work_m": 43.7,
            "eff_price": 22.6 / 0.571,
            "ins_per_tok": 137.0,
            "cyc_per_tok": 31.1,
        },
    }

    early_non_enc = {c: early_slow[c]["bodies"] - early_slow[c]["encoder"] for c in ("sqlite3", "raddbg")}
    early_helpers = {
        c: early_non_enc[c] - early_slow[c]["walk (replaced)"] - early_slow[c]["serial (stays)"]
        for c in ("sqlite3", "raddbg")
    }
    sums_non_enc = {c: early_sums_cyc[c]["bodies"] - early_sums_cyc[c]["encoder"] for c in ("sqlite3", "raddbg")}
    sums_helpers = {
        c: sums_non_enc[c] - early_sums_cyc[c]["walk (replaced)"] - early_sums_cyc[c]["serial (stays)"]
        for c in ("sqlite3", "raddbg")
    }
    assert abs(early_non_enc["sqlite3"] - 21.668) < 0.01
    assert abs(early_non_enc["raddbg"] - 67.990) < 0.01

    # ------------------------------------------------------------------
    # 2. Dual-Corpus Structural Lock & C17 Corpus Frequencies
    # ------------------------------------------------------------------
    u_sq, _, fb_sq = load_final_branch("sqlite3", totals["sqlite3"])
    u_rd, _, fb_rd = load_final_branch("raddbg", totals["raddbg"])

    top_pct_sq = sum(fb_sq.values()) / totals["sqlite3"] * 100.0
    top_pct_rd = sum(fb_rd.values()) / totals["raddbg"] * 100.0
    tail_pct_sq = u_sq - top_pct_sq
    tail_pct_rd = u_rd - top_pct_rd
    tail_m_sq = tail_pct_sq / 100.0 * totals["sqlite3"]
    tail_m_rd = tail_pct_rd / 100.0 * totals["raddbg"]

    shared_ge1 = sorted(
        fn for fn in (set(fb_sq) & set(fb_rd))
        if (fb_sq[fn] / totals["sqlite3"] >= 0.01) and (fb_rd[fn] / totals["raddbg"] >= 0.01)
    )
    shared_m_sq = sum(fb_sq[fn] for fn in shared_ge1)
    shared_m_rd = sum(fb_rd[fn] for fn in shared_ge1)
    assert len(shared_ge1) == 9

    clean_stmt_share = {}
    clean_fn_share = {}
    for c in ("sqlite3", "raddbg"):
        tot_t = wf[c]["clean_stmt_toks"] + wf[c]["dirty_stmt_toks"]
        clean_stmt_share[c] = wf[c]["clean_stmt_toks"] / tot_t
        clean_fn_share[c] = wf[c]["clean_fn_toks"] / tot_t

    print("=== 1. BASELINE, STRUCTURAL LOCK & PARSED C17 FREQUENCIES (M)/(C) ===")
    print(f"sqlite3.c: total={totals['sqlite3']:.1f} M, -10%=-{targets['sqlite3']:.2f} M, FE={fe_totals['sqlite3']:.1f} M, bodies={replay['sqlite3']['bodies']:.1f} M (slow non-enc={early_non_enc['sqlite3']:.2f}: walk={early_slow['sqlite3']['walk (replaced)']:.2f}, serial={early_slow['sqlite3']['serial (stays)']:.2f}, 12 helpers={early_helpers['sqlite3']:.2f}; sums.cyc walk={early_sums_cyc['sqlite3']['walk (replaced)']:.2f}, helpers={sums_helpers['sqlite3']:.2f})")
    print(f"raddbg   : total={totals['raddbg']:.1f} M, -10%=-{targets['raddbg']:.2f} M, FE={fe_totals['raddbg']:.1f} M, bodies={replay['raddbg']['bodies']:.1f} M (slow non-enc={early_non_enc['raddbg']:.2f}: walk={early_slow['raddbg']['walk (replaced)']:.2f}, serial={early_slow['raddbg']['serial (stays)']:.2f}, 13 helpers={early_helpers['raddbg']:.2f}; sums.cyc walk={early_sums_cyc['raddbg']['walk (replaced)']:.2f}, helpers={sums_helpers['raddbg']:.2f})")
    print(f"Shared >=1% functions on BOTH ({len(shared_ge1)}): {shared_m_sq:.2f} M ({shared_m_sq/totals['sqlite3']*100:.1f}%) sq | {shared_m_rd:.2f} M ({shared_m_rd/totals['raddbg']*100:.1f}%) rad")
    print(f"Long tail below rank 97: {tail_m_sq:.2f} M ({tail_pct_sq:.2f}%) sq | {tail_m_rd:.2f} M ({tail_pct_rd:.2f}%) rad")
    print(f"eval_expr L3 loads: {l3_eval['sqlite3']:.1f} K sq | {l3_eval['raddbg']:.1f} K rad")
    print(f"Clean-stmt tokens: sq={clean_stmt_share['sqlite3']*100:.2f}% ({wf['sqlite3']['clean_stmt_toks']}/{wf['sqlite3']['clean_stmt_toks']+wf['sqlite3']['dirty_stmt_toks']}), rad={clean_stmt_share['raddbg']*100:.2f}% ({wf['raddbg']['clean_stmt_toks']}/{wf['raddbg']['clean_stmt_toks']+wf['raddbg']['dirty_stmt_toks']}) | Clean-fn: sq={clean_fn_share['sqlite3']*100:.2f}%, rad={clean_fn_share['raddbg']*100:.2f}%")
    print(f"Parsed C17 counts: rare_decl_stmts={int(first1['sqlite3']['rare_decl_stmts'])}/{int(first1['raddbg']['rare_decl_stmts'])}, OPENI={int(first1['sqlite3']['openi'])}/{int(first1['raddbg']['openi'])}, INITC={int(first1['sqlite3']['initc'])}/{int(first1['raddbg']['initc'])}, local_uses(non-last)={int(first1['sqlite3']['local_uses'])}({int(first1['sqlite3']['local_non_last'])})/{int(first1['raddbg']['local_uses'])}({int(first1['raddbg']['local_non_last'])}) @ {first1['sqlite3']['slots_cyc']:.2f}/{first1['raddbg']['slots_cyc']:.2f} c/t")

    # ------------------------------------------------------------------
    # 3. FAMILY A: Design W+V / W+V+H (Syntax Walk -> Flat L1 Tape -> Vector Kernels)
    #    Pass-2 realistic uses exact RESULT-1 first-*.txt anchor (kernels+ranks+split+press:
    #    9.30 sq / 8.62 rad cyc/tok, BEFORE leaves/calls!), optimistic uses 6.90 cyc/tok (A).
    # ------------------------------------------------------------------
    print("\n=== 2. FAMILY A: DESIGN W+V & W+V+H (PRIMARY slow.txt + DUAL-PROFILE SENSITIVITY) ===")
    wv_results: dict[str, dict[str, float]] = {}
    for c in ("sqlite3", "raddbg"):
        scale = replay[c]["bodies"] / early_non_enc[c]
        walk_m = early_slow[c]["walk (replaced)"] * scale
        serial_m = early_slow[c]["serial (stays)"] * scale
        helpers_m = early_helpers[c] * scale

        non_enc_mis = early_mis[c]["bodies"] - early_mis[c]["encoder"]
        walk_mis_frac = early_mis[c]["walk (replaced)"] / non_enc_mis
        walk_misp_k = replay[c]["misp_k"] * walk_mis_frac
        # Effective replay misp cost = walk_mis_frac * replay.pred_m (matches 10.9 M / 22.6 M exactly)
        walk_misp_m = replay[c]["pred_m"] * walk_mis_frac
        walk_work_m = walk_m - walk_misp_m

        # #5491 Top-100 LBR (S)=81.47% sq / 68.58% rad (54.73% / 38.25% of all FUNC_BODY + 32.9%/44.2% tail);
        # #5230/#5250 IBS Op Bucket B=73.57% sq / 65.94% rad.
        syn_keep_r = 0.78 if c == "sqlite3" else 0.70
        syn_keep_o = 0.72 if c == "sqlite3" else 0.64
        work_keep_r = 0.50
        work_keep_o = 0.42

        p1_stay_no_helpers_r = syn_keep_r * walk_misp_m + work_keep_r * walk_work_m + serial_m
        p1_stay_no_helpers_o = syn_keep_o * walk_misp_m + work_keep_o * walk_work_m + serial_m
        p1_stay_with_helpers_r = p1_stay_no_helpers_r + helpers_m
        p1_stay_with_helpers_o = p1_stay_no_helpers_o + helpers_m

        gross_r = -((1.0 - syn_keep_r) * walk_misp_m + (1.0 - work_keep_r) * walk_work_m)
        gross_o = -((1.0 - syn_keep_o) * walk_misp_m + (1.0 - work_keep_o) * walk_work_m)

        # Pass 2 replacement cost:
        #   Realistic: exact measured RESULT-1 kernels+ranks+split+press (9.30 sq / 8.62 rad cyc/tok,
        #              which EXCLUDES leaves & calls!) + L1I refill (400 lines/chunk x 8 cyc)
        #   Optimistic: 6.90 cyc/tok (20-26% below RESULT-1 anchor) + L1I refill (250 lines/chunk x 8 cyc)
        bt = body_toks[c]
        chunks = 89 if c == "sqlite3" else 240
        p2_rate_r = first1[c]["p2_anchor_cyc"]  # 9.30 sq / 8.62 rad (M)
        p2_rate_o = 6.90  # (A) optimistic
        p2_r = bt * p2_rate_r + chunks * 400 * 8 / 1e6
        p2_o = bt * p2_rate_o + chunks * 250 * 8 / 1e6

        # Sensitivity: billing Pass 2 only on non-serial body share walk/(walk+serial)
        walk_tok_share = walk_m / (walk_m + serial_m)
        p2_r_walkonly = bt * walk_tok_share * p2_rate_r + chunks * 400 * 8 / 1e6

        net_r = gross_r + p2_r
        net_o = gross_o + p2_o
        net_opt_p1_meas_p2 = gross_o + p2_r

        # Extended Design W+V+H: also moves all 12/13 semantic helper categories into Pass 2
        # with generous 20% realistic / 40% optimistic net speedup despite RESULT-3.
        wvh_p2_helpers_r = 0.80 * helpers_m
        wvh_p2_helpers_o = 0.60 * helpers_m
        wvh_net_r = net_r - (helpers_m - wvh_p2_helpers_r)
        wvh_net_o = net_o - (helpers_m - wvh_p2_helpers_o)

        # Dual-profile sensitivity: sums.txt cycles + budget.py misp (542 K on RAD)
        s_scale = replay[c]["bodies"] / sums_non_enc[c]
        s_walk = early_sums_cyc[c]["walk (replaced)"] * s_scale
        s_helpers = sums_helpers[c] * s_scale
        b_walk_misp_m = B[c]["misp_m_budget"] * walk_mis_frac
        s_gross_r = -((1.0 - syn_keep_r) * b_walk_misp_m + (1.0 - work_keep_r) * (s_walk - b_walk_misp_m))
        s_net_r = s_gross_r + p2_r
        s_wvh_r = s_net_r - 0.20 * s_helpers

        wv_results[c] = {
            "walk_m": walk_m,
            "serial_m": serial_m,
            "helpers_m": helpers_m,
            "walk_mis_frac": walk_mis_frac,
            "walk_misp_k": walk_misp_k,
            "walk_misp_m": walk_misp_m,
            "walk_work_m": walk_work_m,
            "p1_stay_no_helpers_r": p1_stay_no_helpers_r,
            "p1_stay_no_helpers_o": p1_stay_no_helpers_o,
            "p1_stay_with_helpers_r": p1_stay_with_helpers_r,
            "p1_stay_with_helpers_o": p1_stay_with_helpers_o,
            "gross_r": gross_r,
            "gross_o": gross_o,
            "p2_rate_r": p2_rate_r,
            "p2_r": p2_r,
            "p2_o": p2_o,
            "net_r": net_r,
            "net_o": net_o,
            "net_opt_p1_meas_p2": net_opt_p1_meas_p2,
            "net_r_walkonly": gross_r + p2_r_walkonly,
            "wvh_p2_helpers_r": wvh_p2_helpers_r,
            "wvh_p2_helpers_o": wvh_p2_helpers_o,
            "wvh_net_r": wvh_net_r,
            "wvh_net_o": wvh_net_o,
            "sums_net_r": s_net_r,
            "sums_wvh_r": s_wvh_r,
        }
        print(
            f"{c:8s}: walk={walk_m:.2f} (misp={walk_misp_m:.2f} [{walk_misp_k:.0f}K], work={walk_work_m:.2f}), "
            f"serial={serial_m:.2f}, helpers={helpers_m:.2f} | "
            f"Gross R/O={gross_r:+.2f}/{gross_o:+.2f} M, P2({p2_rate_r:.2f}/6.90)=+{p2_r:.2f}/+{p2_o:.2f} M -> "
            f"W+V NET R/O={net_r:+.2f} ({net_r/totals[c]*100:+.2f}%) / {net_o:+.2f} ({net_o/totals[c]*100:+.2f}%)"
        )
        print(
            f"          W+V+H (20%/40% helper) NET R/O={wvh_net_r:+.2f} ({wvh_net_r/totals[c]*100:+.2f}%) / "
            f"{wvh_net_o:+.2f} ({wvh_net_o/totals[c]*100:+.2f}%) | "
            f"walk-only-P2 R={gross_r+p2_r_walkonly:+.2f} M | sums.cyc+budget.misp W+V/W+V+H R={s_net_r:+.2f}/{s_wvh_r:+.2f} M"
        )
        assert net_r > -targets[c] and net_o > -targets[c]
        assert wvh_net_r > -targets[c] and wvh_net_o > -targets[c]
        assert (gross_r + p2_r_walkonly) > -targets[c]
        assert s_net_r > -targets[c] and s_wvh_r > -targets[c]
    assert wv_results["raddbg"]["gross_o"] > -targets["raddbg"], "RAD W+V gross fails -18.78 M even at Pass2=0"

    # ------------------------------------------------------------------
    # 4. FAMILY B: Design H-Stmt & Zero-Handover Full-Coverage Batching
    # ------------------------------------------------------------------
    print("\n=== 3. FAMILY B: DESIGN H-STMT & ZERO-HANDOVER FULL-COVERAGE BATCH ===")
    hstmt_results: dict[str, dict[str, float]] = {}
    for c in ("sqlite3", "raddbg"):
        bt = body_toks[c]
        f_clean = clean_stmt_share[c]
        dirty_stmts = wf[c]["dirty_stmts"]
        walk_m = wv_results[c]["walk_m"]

        gross_o = -(f_clean * walk_m)
        gross_r = -(0.90 * f_clean * walk_m)

        # Direct 9700X no-handover rates from results-9700x/first-*.txt + exact budget.py rows
        marks_m = bt * first1[c]["marks_cyc"]
        chain_m = bt * f_clean * first1[c]["chain_cyc"]
        names_given_m = B[c]["C_names"] + B[c]["C_given"]  # exact 0.81 sq / 2.04 rad
        jumps_r = B[c]["C_bulk"]  # exact 1.13 sq / 1.92 rad (first-*.txt ctrl is higher: 1.40 / 2.31!)
        jumps_o = f_clean * B[c]["C_bulk"]
        ctrl_first_m = bt * first1[c]["ctrl_cyc"]
        # Statement-boundary switch glue (A: 140/80 cyc x dirty_stmts) + L1I ping-pong (A: 0.60/1.70 M real, half opt)
        l1i_chunk = 0.60 if c == "sqlite3" else 1.70
        switch_r = dirty_stmts * 140 / 1e6 + l1i_chunk
        switch_o = dirty_stmts * 80 / 1e6 + 0.5 * l1i_chunk

        add_r = marks_m + chain_m + names_given_m + jumps_r + switch_r
        add_o = marks_m + chain_m + names_given_m + jumps_o + switch_o
        net_r = gross_r + add_r
        net_o = gross_o + add_o
        no_sw_o = gross_o + marks_m + chain_m + names_given_m + jumps_o
        hstmt_results[c] = {
            "f_clean": f_clean,
            "gross_r": gross_r,
            "gross_o": gross_o,
            "marks_m": marks_m,
            "chain_m": chain_m,
            "names_given_m": names_given_m,
            "jumps_r": jumps_r,
            "jumps_o": jumps_o,
            "ctrl_first_m": ctrl_first_m,
            "switch_r": switch_r,
            "switch_o": switch_o,
            "add_r": add_r,
            "add_o": add_o,
            "net_r": net_r,
            "net_o": net_o,
            "no_sw_o": no_sw_o,
        }
        print(
            f"{c:8s} (clean={f_clean*100:.1f}%, dirty_stmts={dirty_stmts}): "
            f"Gross R/O={gross_r:+.2f}/{gross_o:+.2f} M, Add R/O=+{add_r:.2f}/+{add_o:.2f} M "
            f"(marks={marks_m:.2f}, chain={chain_m:.2f}, names+given={names_given_m:.2f}, jumps={jumps_r:.2f}/{jumps_o:.2f} [first1 ctrl={ctrl_first_m:.2f}], sw+L1I={switch_r:.2f}/{switch_o:.2f}) -> "
            f"NET R/O={net_r:+.2f} ({net_r/totals[c]*100:+.2f}%) / {net_o:+.2f} ({net_o/totals[c]*100:+.2f}%) [no-sw O={no_sw_o:+.2f}]"
        )
        assert net_r > -targets[c] and net_o > -targets[c]
    assert hstmt_results["raddbg"]["net_o"] > 0.0 and hstmt_results["raddbg"]["no_sw_o"] > 0.0

    # Zero-handover full-coverage batching derived directly from budget.py + RESULT-1/2/3:
    # Gross embeds budget.py Part 1 (s1) + Part 2 (s2) + RESULT-1 delta + 100% deletion of C_ops + lists (or dec).
    # Every replacement term is explicitly parameterized (ops x cyc/op, lines x chunks x 8 cyc) and marked (A):
    fc_res: dict[str, dict[str, float]] = {}
    for c in ("sqlite3", "raddbg"):
        b = B[c]
        gross_with_lists = -(b["s1"] + b["s2"] - b["measured_first"] + b["C_ops"] + b["measured_lists"])
        gross_with_dec = -(b["s1"] + b["s2"] - b["measured_first"] + b["C_ops"] + b["dec"])
        esc_k = b["esc_k"]  # 18.2 K sq / 131.7 K rad
        chunks = 89 if c == "sqlite3" else 240
        rounds = 15.2 if c == "sqlite3" else 18.8
        # Itemized replacement cost (A) grounded in RESULT-2 (303 / 246 cyc/op) & RESULT-3 (2.29/1.97 M RAD, 0.24/0.19 M SQ):
        # 1) Irreducible heavy tail (full+indirect calls: 914 sq / 4,234 rad; always_inline 479 rad; assert stmt-exprs;
        #    complex SysV structs, ?:/&&v/||v, casts/FP/vectors/bitfields/div): 15% opt @ 220/180 c, 20% real @ 303/246 c
        tail_o = (0.15 * esc_k) * (220 if c == "sqlite3" else 180) / 1000.0
        tail_r = (0.20 * esc_k) * (303 if c == "sqlite3" else 246) / 1000.0
        # 2) RESULT-2 unlowered ops (479 always_inline, assert, local sizeof, 12K k==0 init) + identical-object parity (29.6%/76.5% mismatch)
        parity_o = 0.30 if c == "sqlite3" else 1.20
        parity_r = 0.60 if c == "sqlite3" else 2.20
        # 3) New batch kernel suites covering remaining ~80-85% of escaping ops:
        #    calls+init (RESULT-3 non-L1I/loop portion: 0.035/0.035 sq; 1.84/2.15 rad — note total RESULT-3 add incl. L1I+loops is 0.19/0.24 sq, 1.97/2.29 rad)
        #    + 5 additional kernel suites (structs-by-value, mixed-width/FP/vec/div binop, const/sizeof, ?:/&&v/||v, casts/strings) @ 35 opt / 55 real c/op
        if c == "sqlite3":
            kern_o = 0.04 + (0.85 * esc_k - 0.30) * 35 / 1000.0  # ~15.2 K ops x 35 c
            kern_r = 0.04 + (0.80 * esc_k - 0.29) * 55 / 1000.0  # ~14.3 K ops x 55 c
        else:
            kern_o = 1.54 + (0.85 * esc_k - 41.4) * 35 / 1000.0  # RESULT-3 calls+init non-L1I/loop (1.54 M) + 70.5 K ops x 35 c
            kern_r = 1.70 + (0.80 * esc_k - 38.0) * 55 / 1000.0  # RESULT-3 calls+init non-L1I/loop (1.70 M) + 67.4 K ops x 55 c
        # 4) L1I->L2 refill for +45 KiB (703 lines) opt / +65 KiB (1,016 lines) real new kernel suites (total ~123-143 KiB = ~4x 32 KiB L1I)
        l1i_o = chunks * 703 * 8 / 1e6
        l1i_r = chunks * 1016 * 8 / 1e6
        # 5) Extra per-round loop dispatch & exit mispredicts across 7 new kernel suites (~60% active x 0.4 bmiss x 25.6/37 c)
        loops_o = 7 * 0.6 * rounds * chunks * (0.4 * 25.6 + 15 * 0.19) / 1e6
        loops_r = 7 * 0.6 * rounds * chunks * (0.4 * 37.0 + 15 * 0.19) / 1e6

        add_o = tail_o + parity_o + kern_o + l1i_o + loops_o
        add_r = tail_r + parity_r + kern_r + l1i_r + loops_r
        fc_res[c] = {
            "gross_lists": gross_with_lists,
            "gross_dec": gross_with_dec,
            "add_o": add_o,
            "add_r": add_r,
            "net_o": gross_with_lists + add_o,
            "net_r": gross_with_lists + add_r,
            "net_dec_o": gross_with_dec + add_o,
            "net_dec_r": gross_with_dec + add_r,
            "tail_o": tail_o,
            "tail_r": tail_r,
            "kern_o": kern_o,
            "kern_r": kern_r,
            "l1i_o": l1i_o,
            "l1i_r": l1i_r,
            "loops_o": loops_o,
            "loops_r": loops_r,
        }
        print(
            f"Full-Cov {c:7s}: gross(lists/dec)={gross_with_lists:+.2f}/{gross_with_dec:+.2f}, "
            f"add R/O=+{add_r:.2f}/+{add_o:.2f} (tail={tail_r:.2f}/{tail_o:.2f}, par={parity_r:.2f}/{parity_o:.2f}, kern={kern_r:.2f}/{kern_o:.2f}, L1I={l1i_r:.2f}/{l1i_o:.2f}, loops={loops_r:.2f}/{loops_o:.2f}) -> "
            f"NET(lists) R/O={fc_res[c]['net_r']:+.2f} ({fc_res[c]['net_r']/totals[c]*100:+.2f}%) / "
            f"{fc_res[c]['net_o']:+.2f} ({fc_res[c]['net_o']/totals[c]*100:+.2f}%) [dec O={fc_res[c]['net_dec_o']:+.2f}]"
        )
    assert fc_res["raddbg"]["net_r"] > -targets["raddbg"] and fc_res["raddbg"]["net_o"] > -targets["raddbg"]
    assert fc_res["sqlite3"]["net_r"] > -targets["sqlite3"]

    # ------------------------------------------------------------------
    # 5. FAMILY E: Whole-Compiler Non-Overlapping 9-Stage Composite Ceiling
    #    Post-review cleaned: ZERO double-counting of shipped #5486 (M#11/13/14/17),
    #    #5490 M1-M4b, #6496 (79412b83a), #6504/A7_SHUNT_LUT, -enable-ipra/cc.layout,
    #    ZERO refuted #5687 items (items-1a-1b-2-4), P7 realistic=0 (line_l2 regressed),
    #    h49 de-overlapped (-3.50/-4.40 RAD), and #6506 unref=0 (diagnostics parity).
    # ------------------------------------------------------------------
    decl_sub = [
        ("codex/6506-typed-tables (h49 timed -0.20%/-2.34%, de-overlapped)", -0.09, -0.15, -3.50, -4.40),
        ("rem_lower carry-over avoid (status.md mmv.py)", -0.05, -0.10, -0.45, -0.66),
        ("P4 non-macro WF_TOK_SPELL only (RESULT-4; macro tiles kept)", -0.08, -0.15, -0.45, -0.80),
    ]
    body_sub = [
        ("Part 2 standalone (budget.py jumps+local decls, -walk glue)", -0.50, -0.92, -0.30, -0.57),
        ("#5491 unshipped residual (M#10 only; M#11/13/14/17 shipped, M#23 rev)", 0.00, -0.05, 0.00, -0.10),
        ("Residual non-lvalue conformance trim (A; #6496 shipped, hf regressed)", 0.00, -0.10, -0.10, -0.35),
        ("RAD body init_local + struct-copy + const_val tuning (A)", 0.00, -0.05, -0.40, -1.10),
    ]
    decl_sq_r, decl_sq_o = sum(x[1] for x in decl_sub), sum(x[2] for x in decl_sub)
    decl_rd_r, decl_rd_o = sum(x[3] for x in decl_sub), sum(x[4] for x in decl_sub)
    body_sq_r, body_sq_o = sum(x[1] for x in body_sub), sum(x[2] for x in body_sub)
    body_rd_r, body_rd_o = sum(x[3] for x in body_sub), sum(x[4] for x in body_sub)

    composite_rows = [
        ("1. kernel (#5673 Floor A) (M)", 3.3, 22.1, -0.10, -0.10, -1.50, -1.50),
        ("2. lexer (residual non-V3.5-A) (A)", 3.7, 15.8, -0.05, -0.20, -0.25, -1.00),
        ("3. names (residual non-V4-A/rank) (A)", 3.6, 18.1, -0.05, -0.25, -0.35, -1.50),
        ("4. directives (P8 #define tail + P7 opt only; #5687-2) (M)/(C)", 5.2, 13.5, -0.07, -0.29, -0.35, -1.05),
        ("5. macro expansion (residual Bucket d) (A)", 3.6, 15.2, -0.10, -0.40, -0.50, -1.80),
        ("6. declarations (h49 de-ovlp + carry + P4; unref=0) (M)/(C)", 3.6, 24.7, decl_sq_r, decl_sq_o, decl_rd_r, decl_rd_o),
        ("7. bodies (Part 2 + resid; #5486/#5687/#6496=0) (M)/(A)", 21.6, 66.3, body_sq_r, body_sq_o, body_rd_r, body_rd_o),
        ("8. encoder + object (#5240 dead patches) (A)", 1.7, 4.5, -0.05, -0.20, -0.20, -0.60),
        ("9. rest (memcpy/glue) (A)", 0.9, 7.6, -0.05, -0.15, -0.30, -0.90),
    ]
    assert abs(sum(r[1] for r in composite_rows) - totals["sqlite3"]) < 1e-9
    assert abs(sum(r[2] for r in composite_rows) - totals["raddbg"]) < 1e-9
    n_mechs = 7 + len(decl_sub) + len(body_sub)  # 14 distinct mechanisms (P8+P7 counted in stage 4 = 15 with P7 opt)

    comp_sq_r = sum(r[3] for r in composite_rows)
    comp_sq_o = sum(r[4] for r in composite_rows)
    comp_rad_r = sum(r[5] for r in composite_rows)
    comp_rad_o = sum(r[6] for r in composite_rows)

    print(f"\n=== 4. FAMILY E: CLEANED 9-STAGE COMPOSITE CEILING ({n_mechs} MECHANISMS, ZERO DOUBLE-COUNTING) ===")
    for name, sb, rb, sr, so, rr, ro in composite_rows:
        print(f"  {name:63s} | sq: {sr:+5.2f} / {so:+5.2f} (of {sb:4.1f}) | rad: {rr:+6.2f} / {ro:+6.2f} (of {rb:4.1f})")
    print(
        f"  {'TOTAL 9-STAGE COMPOSITE':63s} | sq: {comp_sq_r:+5.2f} ({comp_sq_r/totals['sqlite3']*100:+5.2f}%) / "
        f"{comp_sq_o:+5.2f} ({comp_sq_o/totals['sqlite3']*100:+5.2f}%) | "
        f"rad: {comp_rad_r:+6.2f} ({comp_rad_r/totals['raddbg']*100:+5.2f}%) / "
        f"{comp_rad_o:+6.2f} ({comp_rad_o/totals['raddbg']*100:+5.2f}%)"
    )
    # Post-review cleaned 9-stage composite FAILS BOTH CORPORA even in optimistic mode (-6.59% sq, -8.70% rad)!
    assert comp_sq_r > -targets["sqlite3"] and comp_rad_r > -targets["raddbg"]
    assert comp_sq_o > -targets["sqlite3"] and comp_rad_o > -targets["raddbg"]

    # ------------------------------------------------------------------
    # 6. Cross-Family Substitutions & Dual-Corpus Pareto Squeeze
    # ------------------------------------------------------------------
    non_body_sq_r = comp_sq_r - body_sq_r
    non_body_sq_o = comp_sq_o - body_sq_o
    non_part2_body_sq_r = body_sq_r - body_sub[0][1]
    non_part2_body_sq_o = body_sq_o - body_sub[0][2]
    non_body_rad_r = comp_rad_r - body_rd_r
    non_body_rad_o = comp_rad_o - body_rd_o
    non_part2_body_rad_r = body_rd_r - body_sub[0][3]
    non_part2_body_rad_o = body_rd_o - body_sub[0][4]

    ungated_sq_r = non_body_sq_r + hstmt_results["sqlite3"]["net_r"] + non_part2_body_sq_r
    ungated_sq_o = non_body_sq_o + hstmt_results["sqlite3"]["net_o"] + non_part2_body_sq_o
    ungated_rad_r = non_body_rad_r + hstmt_results["raddbg"]["net_r"] + non_part2_body_rad_r
    ungated_rad_o = non_body_rad_o + hstmt_results["raddbg"]["net_o"] + non_part2_body_rad_o

    fullcov_all8_sq_r = fc_res["sqlite3"]["net_r"] + non_body_sq_r
    fullcov_all8_rad_r = fc_res["raddbg"]["net_r"] + non_body_rad_r

    wv_all8_sq_r = wv_results["sqlite3"]["net_r"] + non_body_sq_r
    wv_all8_rad_r = wv_results["raddbg"]["net_r"] + non_body_rad_r
    wvh_all8_sq_r = wv_results["sqlite3"]["wvh_net_r"] + non_body_sq_r
    wvh_all8_rad_r = wv_results["raddbg"]["wvh_net_r"] + non_body_rad_r
    wv_optp1_measp2_all8_sq = wv_results["sqlite3"]["net_opt_p1_meas_p2"] + non_body_sq_o
    wv_optp1_measp2_all8_rad = wv_results["raddbg"]["net_opt_p1_meas_p2"] + non_body_rad_o

    print("\n=== 5. CROSS-FAMILY SUBSTITUTIONS & DUAL-CORPUS PARETO SQUEEZE ===")
    print(f"Non-body 8 stages (1..6,8,9): sq R/O={non_body_sq_r:+.2f}/{non_body_sq_o:+.2f} M | rad R/O={non_body_rad_r:+.2f}/{non_body_rad_o:+.2f} M")
    print(f"Ungated H-Stmt + 9-stage (Real)    : sq={ungated_sq_r:+.2f} M ({ungated_sq_r/totals['sqlite3']*100:+.2f}%) | rad={ungated_rad_r:+.2f} M ({ungated_rad_r/totals['raddbg']*100:+.2f}%) -> FAILS BOTH")
    print(f"Ungated H-Stmt + 9-stage (Opt)     : sq={ungated_sq_o:+.2f} M ({ungated_sq_o/totals['sqlite3']*100:+.2f}%) | rad={ungated_rad_o:+.2f} M ({ungated_rad_o/totals['raddbg']*100:+.2f}%) -> FAILS RAD (short {targets['raddbg']+ungated_rad_o:.2f} M)")
    print(f"Magic RAD-off H-Stmt (Real)        : sq={ungated_sq_r:+.2f} M ({ungated_sq_r/totals['sqlite3']*100:+.2f}%) | rad={comp_rad_r:+.2f} M ({comp_rad_r/totals['raddbg']*100:+.2f}%) -> FAILS BOTH")
    print(f"Full-Cov Batch + 8 Stages (Real)   : sq={fullcov_all8_sq_r:+.2f} M ({fullcov_all8_sq_r/totals['sqlite3']*100:+.2f}%) [dec {fc_res['sqlite3']['net_dec_r']+non_body_sq_r:+.2f} M] | rad={fullcov_all8_rad_r:+.2f} M ({fullcov_all8_rad_r/totals['raddbg']*100:+.2f}%) -> FAILS RAD (short {targets['raddbg']+fullcov_all8_rad_r:.2f} M)")
    print(f"W+V + 8 Stages (Real)              : sq={wv_all8_sq_r:+.2f} M ({wv_all8_sq_r/totals['sqlite3']*100:+.2f}%) | rad={wv_all8_rad_r:+.2f} M ({wv_all8_rad_r/totals['raddbg']*100:+.2f}%) -> FAILS BOTH")
    print(f"W+V+H + 8 Stages (Real)            : sq={wvh_all8_sq_r:+.2f} M ({wvh_all8_sq_r/totals['sqlite3']*100:+.2f}%) | rad={wvh_all8_rad_r:+.2f} M ({wvh_all8_rad_r/totals['raddbg']*100:+.2f}%) -> FAILS BOTH")
    print(f"W+V (Opt P1, Meas P2) + 8 Stg (Opt): sq={wv_optp1_measp2_all8_sq:+.2f} M ({wv_optp1_measp2_all8_sq/totals['sqlite3']*100:+.2f}%) | rad={wv_optp1_measp2_all8_rad:+.2f} M ({wv_optp1_measp2_all8_rad/totals['raddbg']*100:+.2f}%) -> FAILS BOTH")
    assert ungated_sq_r > -targets["sqlite3"] and ungated_rad_r > -targets["raddbg"]
    assert ungated_rad_o > -targets["raddbg"]
    assert fullcov_all8_rad_r > -targets["raddbg"]
    assert (fc_res["sqlite3"]["net_dec_r"] + non_body_sq_r) > -targets["sqlite3"]
    assert wv_all8_sq_r > -targets["sqlite3"] and wv_all8_rad_r > -targets["raddbg"]
    assert wvh_all8_sq_r > -targets["sqlite3"] and wvh_all8_rad_r > -targets["raddbg"]
    assert wv_optp1_measp2_all8_sq > -targets["sqlite3"] and wv_optp1_measp2_all8_rad > -targets["raddbg"]

    # ------------------------------------------------------------------
    # 7. Sensitivity sweep for Design W+V across bmiss = 25.6, 33.0, 37.0, 40.0 cyc
    # ------------------------------------------------------------------
    print("\n=== 6. DESIGN W+V BMISS PRICE SENSITIVITY (25.6 - 40.0 cyc/misp, AT MEASURED 9.30/8.62 P2) ===")
    for bp_price in (25.6, 33.0, 37.0, 40.0):
        row_s = []
        for c in ("sqlite3", "raddbg"):
            w = wv_results[c]
            misp_m = w["walk_misp_k"] * bp_price / 1000.0
            work_m = w["walk_m"] - misp_m
            syn_keep = 0.78 if c == "sqlite3" else 0.70
            gross = -((1.0 - syn_keep) * misp_m + 0.50 * work_m)
            net = gross + w["p2_r"]
            row_s.append(f"{c}: gross={gross:+.2f}, net={net:+.2f} M ({net/totals[c]*100:+.2f}%)")
            assert net > -targets[c]
        print(f"  bmiss={bp_price:4.1f}c -> " + " | ".join(row_s))

    # ------------------------------------------------------------------
    # 8. Break-even thresholds for Falsifiable Challenge Experiments (Two Oracle Builds)
    #    Build 1 (Frame 1 — W+V: Pass 1 keeps 12/13 semantic helpers, strips walk semantic/codegen):
    #      Pass 1 (walk_syn + serial + helpers) <= bodies - target - p2_o
    #    Build 2 (Frame 2 — W+V+H: Pure-syntax Pass 1 also omits 12/13 helpers; Pass 2 pays p2_o + 0.60*helpers):
    #      Pass 1 (walk_syn + serial) <= bodies - target - (p2_o + 0.60 * helpers)
    # ------------------------------------------------------------------
    print("\n=== 7. FALSIFIABLE CHALLENGE STOP RULES (TWO PASS-1 ORACLE BUILDS) ===")
    for c, label in (("sqlite3", "sqlite3.c"), ("raddbg", "raddbg   ")):
        w = wv_results[c]
        bodies = replay[c]["bodies"]
        f1_max = bodies - targets[c] - w["p2_o"]
        f1_req = targets[c] + w["p2_o"]
        f2_max = bodies - targets[c] - (w["p2_o"] + w["wvh_p2_helpers_o"])
        f2_req = targets[c] + w["p2_o"] + w["wvh_p2_helpers_o"]
        print(
            f"{label} Build 1 (keeps helpers) : must save >= {f1_req:.2f} M ({f1_req/bodies*100:.1f}% of bodies), "
            f"Pass 1 <= {f1_max:.2f} M (vs floor {w['p1_stay_with_helpers_o']:.2f}-{w['p1_stay_with_helpers_r']:.2f} M)"
        )
        print(
            f"{label} Build 2 (pure syntax)   : must save >= {f2_req:.2f} M ({f2_req/bodies*100:.1f}% of bodies), "
            f"Pass 1 <= {f2_max:.2f} M (vs floor {w['p1_stay_no_helpers_o']:.2f}-{w['p1_stay_no_helpers_r']:.2f} M)"
        )
        assert f1_max < w["p1_stay_with_helpers_o"]
        assert f2_max < w["p1_stay_no_helpers_o"]

    print("\nALL ASSERTIONS PASSED (RESULT-5 POST-REVIEW NO-GO VERIFIED).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
