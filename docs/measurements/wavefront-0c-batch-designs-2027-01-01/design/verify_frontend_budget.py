#!/usr/bin/env python3
"""Offline verification of the strict-0C front-end pass-elimination design (buster#4961).

Reads pinned measurements from buster-performance@704a076f6e directly on disk and
recomputes every baseline row, measured byte-traffic ledger, repeated-work pool,
added-work line, scenario total, bmiss sensitivity sweep, break-even bound, and
stop-rule threshold for Design F (L1-Hot Fused Micro-Tile Wavefront) and
Design F+T (+ Direct Static-Table / Macro-to-Data Bypass).

Sign convention matches design/whole.md, design/RESULT-3-revised-batch-nogo.md,
and prompts/refute.md: negative cycle deltas (-X.XX M) indicate cycles SAVED
(faster compile time); positive deltas (+X.XX M) indicate regressions (slower).
"""

from __future__ import annotations

import pathlib
import re
import sys

HERE = pathlib.Path(__file__).resolve().parent
MEAS = HERE.parent.parent  # docs/measurements/
DEC29 = MEAS / "wavefront-0c-after-6826-4961-2026-12-29" / "profile-9700x"
STRICT10X = MEAS / "wavefront-4961-strict-10x-2026-12-26" / "tables"


def load_final_branch(corpus: str, total_mcyc: float) -> dict[str, float]:
    path = DEC29 / "final-branch" / f"{corpus}.txt"
    out: dict[str, float] = {}
    for line in path.read_text().splitlines():
        m = re.match(r"^U\s+([0-9.]+)%\s+(\S+)", line)
        if m:
            out[m.group(2)] = float(m.group(1)) / 100.0 * total_mcyc
    return out


def load_functions_dec29(corpus: str) -> dict[str, dict[str, float]]:
    path = DEC29 / f"functions-{corpus}.txt"
    out: dict[str, dict[str, float]] = {}
    for line in path.read_text().splitlines():
        m = re.match(
            r"^(\S+)\s+([0-9.]+)\s+([0-9]+)\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)$",
            line.strip(),
        )
        if m:
            out[m.group(1)] = {
                "pct": float(m.group(2)),
                "kcyc": float(m.group(3)),
                "misp_k": float(m.group(4)),
                "stli_k": float(m.group(5)),
                "l1i_k": float(m.group(6)),
                "l3_k": float(m.group(7)),
            }
    return out


def load_work_tsv() -> dict[str, dict[str, int]]:
    out: dict[str, dict[str, int]] = {}
    lines = (STRICT10X / "work.tsv").read_text().splitlines()
    hdr = lines[0].split("\t")
    for line in lines[1:]:
        cols = line.split("\t")
        row = dict(zip(hdr, cols))
        if row["mode"] == "batch" and row["project"] in ("sqlite3", "raddbg"):
            out[row["project"]] = {
                k: int(v)
                for k, v in row.items()
                if k not in ("mode", "project", "digest")
            }
    return out


def load_functions_tsv() -> dict[str, dict[str, dict[str, int]]]:
    out: dict[str, dict[str, dict[str, int]]] = {"sqlite3": {}, "raddbg": {}}
    lines = (STRICT10X / "functions.tsv").read_text().splitlines()
    hdr = lines[0].split("\t")
    for line in lines[1:]:
        cols = line.split("\t")
        if cols[0] == "batch" and cols[1] in out:
            out[cols[1]][cols[2]] = {
                hdr[i]: int(cols[i]) for i in range(3, len(hdr))
            }
    return out


def load_paired_rank() -> dict[str, dict[str, float]]:
    out: dict[str, dict[str, float]] = {}
    lines = (STRICT10X / "paired.tsv").read_text().splitlines()
    hdr = lines[0].split("\t")
    for line in lines[1:]:
        cols = line.split("\t")
        row = dict(zip(hdr, cols))
        if row["design"] == "rank" and row["mode"] == "batch" and row["project"] in ("sqlite3", "raddbg"):
            out[row["project"]] = {
                "ratio": float(row["ratio"]),
                "wins": float(row["wins"]),
                "pads": float(row["pads"]),
            }
    return out


def load_mechanisms_rank() -> dict[str, dict[str, float]]:
    out: dict[str, dict[str, float]] = {}
    lines = (STRICT10X / "mechanisms.tsv").read_text().splitlines()
    hdr = lines[0].split("\t")
    for line in lines[1:]:
        cols = line.split("\t")
        row = dict(zip(hdr, cols))
        if row["design"] == "rank" and row["mode"] == "batch" and row["project"] in ("sqlite3", "raddbg"):
            out[row["project"]] = {
                "d_Mcy": float(row["d_Mcy"]),
                "d_Mins": float(row["d_Mins"]),
                "d_Mmiss": float(row["d_Mmiss"]),
            }
    return out


def load_budget_rows() -> dict[str, dict[str, object]]:
    txt = (HERE / "count" / "budget.py").read_text()
    ns: dict[str, object] = {}
    prefix = txt.split("scalar=")[0]
    exec(prefix, ns)
    return ns["P"]  # type: ignore[return-value]


def main() -> int:
    P = load_budget_rows()
    work = load_work_tsv()
    fns = load_functions_tsv()
    rank_pair = load_paired_rank()
    rank_mech = load_mechanisms_rank()

    corpora = [
        ("sqlite3", "sqlite3.c", 47.2),
        ("raddbg", "raddbg_main.c", 187.8),
    ]
    fb = {short: load_final_branch(short, tot) for short, _, tot in corpora}
    f29 = {short: load_functions_dec29(short) for short, _, _ in corpora}

    print("=== 1. STRICT 0C BASELINE RECONCILIATION (buster-performance@704a076f6e) ===")
    fe_totals: dict[str, float] = {}
    targets_10pct: dict[str, float] = {}
    for short, bname, expected_tot in corpora:
        d = P[bname]
        rows = d["rows"]  # type: ignore[index]
        k_now = d["kernel"][0]  # type: ignore[index]
        b_now = d["bodies"][2]  # type: ignore[index]
        tot = sum(v[2] for v in rows.values()) + k_now + b_now
        assert abs(tot - expected_tot) < 0.05, f"{short}: {tot} != {expected_tot}"
        fe_keys = ("lexer", "names", "directives", "macro expansion", "declarations")
        fe_sum = sum(rows[k][2] for k in fe_keys)
        fe_ins = sum(rows[k][0] for k in fe_keys)
        fe_misp = sum(rows[k][1] for k in fe_keys)
        fe_totals[short] = fe_sum
        targets_10pct[short] = 0.10 * tot
        print(
            f"  {bname:14s}: total={tot:5.1f} M  FE={fe_sum:4.1f} M ({100*fe_sum/tot:4.1f}%)  "
            f"10% target=-{targets_10pct[short]:5.2f} M ({100*targets_10pct[short]/fe_sum:4.1f}% of FE)  "
            f"FE_ins={fe_ins:6.2f} M  FE_misp={fe_misp:5.1f} K"
        )
        for k in fe_keys:
            ins, misp, cyc = rows[k]
            print(f"    - {k:16s}: {cyc:5.1f} M ({ins:6.2f} M ins, {misp:5.1f} K misp)")
        lex_fb = fb[short]["wf_lex_tile_core"] + fb[short].get("wf_lex_hex_bytes", 0.0) + fb[short]["wf_parse_ints_batch"]
        spell_fb = fb[short]["wf_restore_spelled_ints_range"] + fb[short].get("wf_spell_decode_batch", 0.0)
        struct_fb = fb[short]["wf_structure_tile"]
        print(
            f"    [final-branch] lex_core+hex+parse_ints={lex_fb:.2f} M (budget lexer={rows['lexer'][2]:.1f} M); "
            f"restore_spelled+decode={spell_fb:.2f} M; structure_tile={struct_fb:.2f} M"
        )
        print(
            f"    [work.tsv] entered_B={work[short]['entered_B']:,} lex={work[short]['lex']:,} "
            f"pp={work[short]['pp']:,} idents={work[short]['ident_stats']:,} "
            f"tiles={work[short]['tiles']} overlap={work[short]['overlap']:,} "
            f"rank_ratio={rank_pair[short]['ratio']:.4f} (+{rank_mech[short]['d_Mcy']:.2f} M cyc, "
            f"+{rank_mech[short]['d_Mmiss']*1000:.1f} K bmiss)"
        )

    print("\n=== 2. MEASURED MATERIALIZATION BYTE TRAFFIC (Dec 26 functions.tsv + Dec 29 PMU) ===")
    tracked_fns = [
        ("wf_lex_tile_core", "lex_tile_core"),
        ("wf_intern_block_scan", "intern_block_scan"),
        ("wf_parse_ints_batch", "parse_ints_batch"),
        ("wf_pp_expand_raw_to_tile", "pp_expand_raw_to_tile"),
        ("wf_restore_spelled_ints_range", "restore_spelled_ints_range"),
        ("wf_structure_tile", "structure_tile"),
        ("wf_pp_count_newlines_avx512", "pp_count_newlines_avx512"),
        ("wf_inl_store_body_packed_cold", "inl_store_body_packed_cold"),
        ("wf_inl_expand_data_cold", "inl_expand_data_cold"),
    ]
    for short, bname, _ in corpora:
        r_tot = w_tot = i_tot = 0
        print(f"\n  {bname} (entered = {work[short]['entered_B']/1e6:.2f} MB):")
        for fn, short_fn in tracked_fns:
            row = fns[short].get(fn)
            if not row:
                continue
            r_tot += row["read_B"]
            w_tot += row["written_B"]
            i_tot += row["ins"]
            fb_name = "wf_pp_newlines_avx512" if fn == "wf_pp_count_newlines_avx512" else fn
            pmu = f29[short].get(short_fn, {})
            stli = pmu.get("stli_k", 0.0)
            l3 = pmu.get("l3_k", 0.0)
            print(
                f"    {fn:32s}: ins={row['ins']/1e6:5.2f} M  read={row['read_B']/1e6:5.2f} MB  "
                f"write={row['written_B']/1e6:5.2f} MB  final_cyc={fb[short].get(fb_name, 0.0):5.2f} M  "
                f"stli={stli:4.1f} K  L3={l3:4.1f} K"
            )
        amp = (r_tot + w_tot) / work[short]["entered_B"]
        print(
            f"    SUBTOTAL (stream passes)        : ins={i_tot/1e6:5.2f} M  "
            f"read={r_tot/1e6:5.2f} MB  write={w_tot/1e6:5.2f} MB  "
            f"traffic_amp={amp:.1f}x entered_B"
        )

    # Single-stage owned repeated-work pools (zero overlap, pinned to 704a076f6e):
    # - R1 fix: #5490 M1, M2, M3a, M3b, M4a, M4b ALREADY LANDED before 704a076f6e.
    #   P8 counts ONLY the remaining #define double-scan on 704a076f6e:
    #     sqlite3: wf_warp_directive_line (0.13 M) + wf_pp_define_known (0.11 M) + wf_pp_define_full_cold (0.07 M) = 0.31 M total.
    #     raddbg:  wf_warp_directive_line (0.79 M) + wf_warp_directive_line_tail (0.38 M) + wf_pp_define_known (1.00 M)
    #              + wf_pp_define_full_cold (<=0.25 M, unlisted below 0.20% in final-branch) = 2.42 M total.
    # - C2 fix: pp.c:3723, 3971, 8943 emit WF_TOK_SPELL inside macro expansions, so P4 cannot elide spelling decode on
    #   macro-expanded tokens without breaking `#` stringize across nested macros (lowers realistic P4).
    # - C3 fix: unit.c:4239-4375 shifts own_text, dyn_line_idx, and 64-tok aligned structural bitmasks on carry-over
    #   (lowers realistic P6).
    p8_sup_sql = (
        fb["sqlite3"]["wf_warp_directive_line"]
        + fb["sqlite3"]["wf_pp_define_known"]
        + fb["sqlite3"]["wf_pp_define_full_cold"]
    )
    p8_sup_rad = (
        fb["raddbg"]["wf_warp_directive_line"]
        + (f29["raddbg"]["warp_directive_line_tail"]["kcyc"] / 1000.0)
        + fb["raddbg"]["wf_pp_define_known"]
        + 0.25  # conservative upper bound for unlisted wf_pp_define_full_cold (<0.20% in final-branch)
    )
    inl_rad = fb["raddbg"]["wf_inl_store_body_packed_cold"] + fb["raddbg"]["wf_inl_expand_data_cold"]

    pools = {
        "sqlite3": {
            # (realistic_gross, optimistic_gross, impossible_100pct_superset_oracle)
            "P1_lex_alt_toklen":      (0.20, 0.35, 0.45),
            "P2_intern_scan_missed":  (fb["sqlite3"]["wf_intern_block_scan"] + fb["sqlite3"]["wf_intern_missed"],
                                       fb["sqlite3"]["wf_intern_block_scan"] + fb["sqlite3"]["wf_intern_missed"],
                                       fb["sqlite3"]["wf_intern_block_scan"] + fb["sqlite3"]["wf_intern_missed"]),
            "P3_intern_src_reload":   (0.20, 0.35, 0.35 + fb["sqlite3"]["wf_parse_ints_batch"]),
            "P4_spell_scan_l3":       (0.12, 0.20, fb["sqlite3"]["wf_restore_spelled_ints_range"]),
            "P5_v35b_pp_lit_bypass":  (0.35, 0.541, 0.541),
            "P6_struct_carry_pragma": (0.10, 0.20, fb["sqlite3"]["wf_structure_tile"] + 0.05),
            "P7_pp_newlines_line":    (0.20, 0.24, fb["sqlite3"]["wf_pp_newlines_avx512"]),
            "P8_define_double_scan":  (0.07, 0.14, p8_sup_sql),
        },
        "raddbg": {
            "P1_lex_alt_toklen":      (0.90, 1.50, 2.00),
            "P2_intern_scan_missed":  (fb["raddbg"]["wf_intern_block_scan"] + fb["raddbg"]["wf_intern_missed"],
                                       fb["raddbg"]["wf_intern_block_scan"] + fb["raddbg"]["wf_intern_missed"],
                                       fb["raddbg"]["wf_intern_block_scan"] + fb["raddbg"]["wf_intern_missed"]),
            "P3_intern_src_reload":   (0.90, 1.50, 1.80 + fb["raddbg"]["wf_parse_ints_batch"]),
            "P4_spell_scan_l3":       (0.65, 1.10, fb["raddbg"]["wf_restore_spelled_ints_range"] + fb["raddbg"]["wf_spell_decode_batch"]),
            "P5_v35b_pp_lit_bypass":  (0.75, 1.482, 1.482),
            "P6_struct_carry_pragma": (0.85, 1.40, fb["raddbg"]["wf_structure_tile"] + 0.50),
            "P7_pp_newlines_line":    (0.48, 0.56, fb["raddbg"]["wf_pp_newlines_avx512"]),
            "P8_define_double_scan":  (0.35, 0.65, p8_sup_rad),
        },
    }

    items_read = {s: fb[s]["wf_items_read"] for s in ("sqlite3", "raddbg")}

    print("\n=== 3. GROSS REMOVABLE REPEATED-WORK POOLS (A = 0, SINGLE-STAGE OWNED) ===")
    gross_totals: dict[str, tuple[float, float, float, float]] = {}
    for short, bname, tot in corpora:
        r_sum = sum(v[0] for v in pools[short].values())
        o_sum = sum(v[1] for v in pools[short].values())
        sup_sum = sum(v[2] for v in pools[short].values()) + items_read[short]
        sup_with_inl = sup_sum + (inl_rad + 0.30 if short == "raddbg" else 0.0)
        gross_totals[short] = (r_sum, o_sum, sup_sum, sup_with_inl)
        print(f"\n  {bname} (10% target = -{targets_10pct[short]:.2f} M):")
        for k, (r, o, sup) in pools[short].items():
            print(f"    {k:24s}: realistic=-{r:5.2f} M  optimistic=-{o:5.2f} M  superset_oracle=-{sup:5.2f} M")
        print(f"    {'(+100% wf_items_read)':24s}: realistic=- 0.00 M  optimistic=- 0.00 M  superset_oracle=-{items_read[short]:5.2f} M")
        if short == "raddbg":
            print(f"    {'(+100% inl pack/unp/st)':24s}: realistic=- 0.00 M  optimistic=- 0.00 M  superset_oracle=-{inl_rad+0.30:5.2f} M")
        print(
            f"    TOTAL GROSS (A=0)       : realistic=-{r_sum:5.2f} M (-{100*r_sum/tot:4.2f}%)  "
            f"optimistic=-{o_sum:5.2f} M (-{100*o_sum/tot:4.2f}%)  "
            f"superset=-{sup_sum:5.2f} M (-{100*sup_sum/tot:4.2f}%)"
            + (f"  [+inl: -{sup_with_inl:5.2f} M (-{100*sup_with_inl/tot:4.2f}%)]" if short == "raddbg" else "")
        )

    assert gross_totals["sqlite3"][2] < targets_10pct["sqlite3"]
    assert gross_totals["raddbg"][2] < targets_10pct["raddbg"]

    # Bottom-up Zen 5 pricing of Added Work (A) for Design F
    # Review fix A2: buffered64 A1 prices retained 64-tok classification (decimal-block fast path, float-join,
    # saw_char->INT, length-class masks, 4x VPCOMPRESS) directly as 0.75-0.85x of MEASURED wf_intern_block_scan
    # cycles (0.359 M / 1.016 M ins = 0.353 cyc/ins on sqlite3; 1.296 M / 5.455 M ins = 0.238 cyc/ins on raddbg),
    # never exceeding 1.0x of wf_intern_block_scan itself, plus 2 scalar ALU insns/64 B for inline \n popcount.
    # sparse64B genuinely runs 8-10x more iterations inside the 64 B byte-lexer at 0.270-0.308 cyc/ins.
    VEC_CPI_OPT = 0.270
    VEC_CPI_REAL = 0.308
    SCA_CPI = 0.190
    L2_LINE = 8.0

    def price_added(short: str, mode: str, bmiss_cyc: float, variant: str = "buffered64") -> dict[str, float]:
        lex_toks_m = work[short]["lex"] / 1e6
        idents_m = work[short]["ident_stats"] / 1e6
        bscan_ins_m = fns[short]["wf_intern_block_scan"]["ins"] / 1e6
        bscan_cyc_m = fb[short]["wf_intern_block_scan"]
        vec_cpi = VEC_CPI_OPT if mode == "optimistic" else VEC_CPI_REAL

        if short == "sqlite3":
            active_64b_k = 103.1  # (10.20 MB - 3.60 MB skipped #if) / 64 B -> 6.51 lex toks / 64 B
            mtiles_k = 1.70       # 864 directive/tile switches + ~836 M=512 splits
            hot_lines_added = 64.0 if mode == "optimistic" else 88.0  # +4.0 to +5.5 KiB in .text.wf_hot_fe
            dir_switches_k = 0.864
        else:
            active_64b_k = 359.4  # (32.35 MB - 6.35 MB raw hex - ~3.0 MB skipped) / 64 B -> 8.17 lex toks / 64 B
            mtiles_k = 7.00       # 2,719 directive/tile switches + ~4,281 M=512 splits
            hot_lines_added = 64.0 if mode == "optimistic" else 88.0
            dir_switches_k = 2.719

        # A1: Inline classification (decimal-block + float-join + saw_char + 4x VPCOMPRESS) + \n popcount
        if variant == "sparse64B":
            ins_a1 = active_64b_k * (16.0 if mode == "optimistic" else 22.0) / 1000.0
            bmiss_a1 = active_64b_k * (0.015 if mode == "optimistic" else 0.030)
            c_a1 = ins_a1 * vec_cpi + (bmiss_a1 * bmiss_cyc) / 1000.0
        else:
            frac = 0.75 if mode == "optimistic" else 0.85
            nl_ins_m = active_64b_k * 2.0 / 1000.0
            ins_a1 = bscan_ins_m * frac + nl_ins_m
            bmiss_a1 = (1.0 if short == "sqlite3" else 3.0) * (0.5 if mode == "optimistic" else 1.0)
            c_a1 = bscan_cyc_m * frac + nl_ins_m * SCA_CPI + (bmiss_a1 * bmiss_cyc) / 1000.0

        # A2: Direct miss-queue push + macro_bits OR per ident + M=512 queue tail drains / residual MLP tax
        ins_a2 = idents_m * (2.0 if mode == "optimistic" else 3.0) + mtiles_k * (45.0 if mode == "optimistic" else 70.0) / 1000.0
        bmiss_a2 = mtiles_k * (2.0 if mode == "optimistic" else 4.0)
        mlp_a2 = (0.04 if short == "sqlite3" else 0.35) * (0.6 if mode == "optimistic" else 1.0)
        c_a2 = ins_a2 * SCA_CPI + (bmiss_a2 * bmiss_cyc) / 1000.0 + mlp_a2

        # A3: Bitmask PP dispatch + L1 suffix copy + WF_TOK_SPELL sidecar revert & post-PP macro-spell + lex_runs rebase
        if short == "sqlite3":
            ins_a3 = 0.35 if mode == "optimistic" else 0.60
            bmiss_a3 = 3.5 if mode == "optimistic" else 7.0
        else:
            ins_a3 = 1.60 if mode == "optimistic" else 2.80
            bmiss_a3 = 12.0 if mode == "optimistic" else 22.0
        c_a3 = ins_a3 * SCA_CPI + (bmiss_a3 * bmiss_cyc) / 1000.0

        # A4: Incremental struct carry + own_text/dyn_line_idx/sliding-window wrap + .text.wf_hot_fe L1I refill
        ins_a4 = lex_toks_m * (0.35 if mode == "optimistic" else 0.60)
        l1i_a4 = (dir_switches_k * 1000.0 * hot_lines_added * (0.25 if mode == "optimistic" else 0.45) * L2_LINE) / 1e6
        c_a4 = ins_a4 * SCA_CPI + l1i_a4

        return {
            "A1_inline_classify_nl": c_a1,
            "A2_micro_intern_mlp":   c_a2,
            "A3_cond_pp_spell_side": c_a3,
            "A4_struct_carry_l1i":   c_a4,
            "total_A":               c_a1 + c_a2 + c_a3 + c_a4,
            "ins_M":                 ins_a1 + ins_a2 + ins_a3 + ins_a4,
            "bmiss_K":               bmiss_a1 + bmiss_a2 + bmiss_a3,
        }

    print("\n=== 4. DESIGN F (L1-HOT FUSED MICRO-TILE WAVEFRONT) BOTTOM-UP BUDGET ===")
    print("  (Sign convention: negative delta = cycles SAVED / faster; positive = regression / slower)")
    for variant in ("buffered64", "sparse64B"):
        print(f"\n  --- Variant: {variant} (primary bmiss = 33.0 cyc; sweep 25.6..40.0) ---")
        for short, bname, tot in corpora:
            r_gross, o_gross, _, _ = gross_totals[short]
            ar_33 = price_added(short, "realistic", 33.0, variant)
            ar_25 = price_added(short, "realistic", 25.6, variant)
            ar_40 = price_added(short, "realistic", 40.0, variant)
            ao_25 = price_added(short, "optimistic", 25.6, variant)
            ao_33 = price_added(short, "optimistic", 33.0, variant)

            # Negative = savings (delta = added - gross)
            d_real_33 = ar_33["total_A"] - r_gross
            d_real_25 = ar_25["total_A"] - r_gross
            d_real_40 = ar_40["total_A"] - r_gross
            d_opt_25 = ao_25["total_A"] - o_gross
            d_opt_33 = ao_33["total_A"] - o_gross

            print(
                f"  {bname:14s}: Gross(R/O)=-{r_gross:5.2f}/-{o_gross:5.2f} M | "
                f"Added(R@33)=+{ar_33['total_A']:5.2f} M [A1={ar_33['A1_inline_classify_nl']:.2f}, "
                f"A2={ar_33['A2_micro_intern_mlp']:.2f}, A3={ar_33['A3_cond_pp_spell_side']:.2f}, "
                f"A4={ar_33['A4_struct_carry_l1i']:.2f}; +{ar_33['ins_M']:.2f}M ins, +{ar_33['bmiss_K']:.1f}K bm]"
            )
            print(
                f"                  Added(O@25.6)=+{ao_25['total_A']:5.2f} M [A1={ao_25['A1_inline_classify_nl']:.2f}, "
                f"A2={ao_25['A2_micro_intern_mlp']:.2f}, A3={ao_25['A3_cond_pp_spell_side']:.2f}, "
                f"A4={ao_25['A4_struct_carry_l1i']:.2f}; +{ao_25['ins_M']:.2f}M ins, +{ao_25['bmiss_K']:.1f}K bm]"
            )
            print(
                f"    NET Delta Realistic (@25.6 / 33 / 40c): {d_real_25:+5.2f} / {d_real_33:+5.2f} / {d_real_40:+5.2f} M "
                f"({100*d_real_33/tot:+5.2f}% @33c vs -10.00% target = -{targets_10pct[short]:.2f} M -> "
                f"SHORT by {targets_10pct[short] + d_real_33:.2f} M)"
            )
            print(
                f"    NET Delta Optimistic (@25.6 / 33c)    : {d_opt_25:+5.2f} / {d_opt_33:+5.2f} M "
                f"({100*d_opt_25/tot:+5.2f}% @25.6c -> SHORT by {targets_10pct[short] + d_opt_25:.2f} M)"
            )
            assert -d_opt_25 < targets_10pct[short]

    print("\n=== 5. EXTENDED DESIGN F+T (DESIGN F + DIRECT STATIC-TABLE / MACRO-TO-DATA BYPASS) ===")
    # h49 timed codex/6506-typed-tables on 9700X (status.md:296): raddbg 1.024 (-2.34% ~ -4.40 M), sqlite3 1.002 (-0.20% ~ -0.09 M)
    # Optimistic raw-macro-to-data bypass (also skipping pp_call_plain/pairs + init token materialization on Zydis):
    #   raddbg: -8.50 M gross + 2.00 M added = -6.50 M net (realistic: -4.40 M measured h49)
    #   sqlite3: only 12K static init elems = 0.31 M total -> -0.09 M realistic / -0.20 M optimistic
    ft_extra = {
        "sqlite3": (0.09, 0.20),
        "raddbg":  (4.40, 6.50),
    }
    for short, bname, tot in corpora:
        r_gross, o_gross, _, _ = gross_totals[short]
        ar_33 = price_added(short, "realistic", 33.0, "buffered64")
        ao_25 = price_added(short, "optimistic", 25.6, "buffered64")
        ft_real = (ar_33["total_A"] - r_gross) - ft_extra[short][0]
        ft_opt = (ao_25["total_A"] - o_gross) - ft_extra[short][1]
        print(
            f"  {bname:14s}: F+T NET Delta Realistic={ft_real:+5.2f} M ({100*ft_real/tot:+5.2f}%)  "
            f"Optimistic={ft_opt:+5.2f} M ({100*ft_opt/tot:+5.2f}%)  "
            f"Target=-{targets_10pct[short]:5.2f} M -> FAIL (short by {targets_10pct[short] + ft_opt:.2f} M opt)"
        )
        assert -ft_opt < targets_10pct[short]

    print("\n=== 6. BREAK-EVEN EQUATIONS & STOP-RULE THRESHOLDS ===")
    for short, bname, tot in corpora:
        r_gross, o_gross, sup_gross, sup_inl = gross_totals[short]
        req = targets_10pct[short]
        ar = price_added(short, "realistic", 33.0, "buffered64")["total_A"]
        ao = price_added(short, "optimistic", 25.6, "buffered64")["total_A"]
        oracle_kill = req + ao
        print(f"  {bname}: Delta_req = -{req:.2f} M (-10.0% of {tot:.1f} M)")
        print(f"    P_real={r_gross:.2f} M, P_opt={o_gross:.2f} M, P_sup={sup_gross:.2f} M" + (f" (+inl: {sup_inl:.2f} M)" if short == "raddbg" else ""))
        print(f"    A_real=+{ar:.2f} M, A_opt=+{ao:.2f} M")
        print(f"    f_eff required on P_opt at A_opt: {100*(req+ao)/o_gross:.1f}%  |  on P_real at A_real: {100*(req+ar)/r_gross:.1f}%")
        print(f"    Superset + A_opt net delta: {ao - sup_inl:+.2f} M vs -{req:.2f} M target -> FAIL by {req - (sup_inl - ao):.2f} M")
        print(
            f"    Zero-cost oracle stop rule: must save >= {oracle_kill:.2f} M ({100*oracle_kill/tot:.2f}% compile, "
            f"{100*oracle_kill/fe_totals[short]:.1f}% FE) BEFORE added work. Offline ceiling = {sup_inl:.2f} M -> REFUTED."
        )
        assert (sup_inl - ao) < req

    print("\nALL CHECKS PASSED: Design F and Design F+T are offline NO-GO against the 10% dual-corpus target.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
