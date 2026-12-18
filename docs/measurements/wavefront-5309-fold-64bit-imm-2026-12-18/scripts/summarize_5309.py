#!/usr/bin/env python3
"""Parse raw 9700X #5309 measurement outputs into audited TSV summaries."""
import json
import re
import statistics
import sys
from pathlib import Path


def parse_pair_txt(path: Path):
    txt = path.read_text()
    m_base = re.search(
        r"^\s*base\s+after itself med=\s*([\d.]+)\s*ms.*after other med=\s*([\d.]+)\s*ms",
        txt,
        re.M,
    )
    m_head = re.search(
        r"^\s*head\s+after itself med=\s*([\d.]+)\s*ms.*after other med=\s*([\d.]+)\s*ms.*after itself\s+([\d.]+),\s*after other\s+([\d.]+)",
        txt,
        re.M,
    )
    if not m_base or not m_head:
        raise ValueError(f"Failed to parse {path}")
    return {
        "base_self": float(m_base.group(1)),
        "base_other": float(m_base.group(2)),
        "head_self": float(m_head.group(1)),
        "head_other": float(m_head.group(2)),
        "ratio_self": float(m_head.group(3)),
        "ratio_other": float(m_head.group(4)),
    }


def parse_stages_txt(path: Path):
    txt = path.read_text()
    m_hdr = re.search(r"mops=(\d+)", txt)
    m_ref = re.search(
        r"uninstrumented_ref:\s*([\d.]+)\s*ms/iter\s*\|\s*cycles=([\d.]+)M\s*insns=([\d.]+)M.*running=([\d.]+)%",
        txt,
    )
    if not m_hdr or not m_ref:
        raise ValueError(f"Failed to parse stages {path}")
    out = {
        "mops": int(m_hdr.group(1)),
        "wall_ms": float(m_ref.group(1)),
        "tot_cyc_m": float(m_ref.group(2)),
        "tot_ins_m": float(m_ref.group(3)),
        "running_pct": float(m_ref.group(4)),
    }
    for st in ("FUNC_BODY", "ENCODE", "ELF_WRITE"):
        ms = re.findall(rf"^{st}\s+(.*)$", txt, re.M)
        if len(ms) < 3:
            raise ValueError(f"Missing stage {st} in {path}")
        p1 = ms[0].split()
        p2 = ms[1].split()
        p3 = ms[2].split()
        out[f"{st}_cyc"] = float(p1[0])
        out[f"{st}_ins"] = float(p1[1])
        out[f"{st}_bmiss"] = float(p1[4])
        out[f"{st}_l1i"] = float(p2[2])
        out[f"{st}_bestal"] = float(p3[2])
    return out


def main():
    if len(sys.argv) != 3:
        print(f"usage: {sys.argv[0]} <raw_out_dir> <summary_dir>", file=sys.stderr)
        sys.exit(2)
    out_dir = Path(sys.argv[1])
    sum_dir = Path(sys.argv[2])
    sum_dir.mkdir(parents=True, exist_ok=True)

    # 1. 3-placement paired cold compile-only A/B
    comp_corpora = ["raddbg", "radbin", "lnk", "sqlite3", "shell", "lua33", "musl1336"]
    with (sum_dir / "ab_compile_3place.tsv").open("w") as f:
        f.write("corpus\tp0_ratio\tp1040_ratio\tp2096_ratio\tmed3_ratio_self\tmed3_base_ms\tmed3_head_ms\tdelta_pct\tmed3_ratio_other\n")
        for c in comp_corpora:
            ps = [parse_pair_txt(out_dir / "ab/pair_compile" / f"{c}_p{p}.txt") for p in (0, 1040, 2096)]
            r_self = statistics.median([x["ratio_self"] for x in ps])
            r_other = statistics.median([x["ratio_other"] for x in ps])
            b_ms = statistics.median([x["base_self"] for x in ps])
            h_ms = statistics.median([x["head_self"] for x in ps])
            f.write(
                f"{c}\t{ps[0]['ratio_self']:.4f}\t{ps[1]['ratio_self']:.4f}\t{ps[2]['ratio_self']:.4f}\t"
                f"{r_self:.4f}\t{b_ms:.3f}\t{h_ms:.3f}\t{(r_self - 1.0) * 100.0:+.2f}%\t{r_other:.4f}\n"
            )

    # 2. --perf-stages 5 (total cyc/ins, mops, FUNC_BODY, ENCODE, L1I, BE_STAL)
    stg_corpora = ["raddbg", "radbin", "lnk", "sqlite3", "shell"]
    with (sum_dir / "perf_stages.tsv").open("w") as f:
        f.write(
            "corpus\tbase_mops\thead_mops\tdelta_mops\tdelta_mops_pct\t"
            "base_tot_cyc_M\thead_tot_cyc_M\tdelta_tot_cyc_pct\t"
            "base_fb_cyc_M\thead_fb_cyc_M\tdelta_fb_cyc_M\tdelta_fb_cyc_pct\t"
            "base_enc_cyc_M\thead_enc_cyc_M\tdelta_enc_cyc_M\tdelta_enc_cyc_pct\t"
            "base_fb_l1i_K\thead_fb_l1i_K\tbase_fb_bestal_M\thead_fb_bestal_M\tmin_running_pct\n"
        )
        for c in stg_corpora:
            sb = parse_stages_txt(out_dir / "ab/stages" / f"{c}_base.txt")
            sh = parse_stages_txt(out_dir / "ab/stages" / f"{c}_head.txt")
            dm = sh["mops"] - sb["mops"]
            dmp = (dm / sb["mops"]) * 100.0
            tcp = (sh["tot_cyc_m"] / sb["tot_cyc_m"] - 1.0) * 100.0
            fbd = sh["FUNC_BODY_cyc"] - sb["FUNC_BODY_cyc"]
            fbp = (fbd / sb["FUNC_BODY_cyc"]) * 100.0
            end = sh["ENCODE_cyc"] - sb["ENCODE_cyc"]
            enp = (end / sb["ENCODE_cyc"]) * 100.0
            min_r = min(sb["running_pct"], sh["running_pct"])
            f.write(
                f"{c}\t{sb['mops']}\t{sh['mops']}\t{dm:+d}\t{dmp:+.2f}%\t"
                f"{sb['tot_cyc_m']:.3f}\t{sh['tot_cyc_m']:.3f}\t{tcp:+.2f}%\t"
                f"{sb['FUNC_BODY_cyc']:.3f}\t{sh['FUNC_BODY_cyc']:.3f}\t{fbd:+.3f}\t{fbp:+.2f}%\t"
                f"{sb['ENCODE_cyc']:.3f}\t{sh['ENCODE_cyc']:.3f}\t{end:+.3f}\t{enp:+.2f}%\t"
                f"{sb['FUNC_BODY_l1i']:.2f}\t{sh['FUNC_BODY_l1i']:.2f}\t"
                f"{sb['FUNC_BODY_bestal']:.3f}\t{sh['FUNC_BODY_bestal']:.3f}\t{min_r:.2f}%\n"
            )

    # 3. Runtime speed paired A/B (SQLite speedtest1 + Lua 5-script suite)
    rt_workloads = ["speedtest1", "lua_arithmetic", "lua_calls", "lua_closures", "lua_strings", "lua_tables"]
    with (sum_dir / "ab_runtime.tsv").open("w") as f:
        f.write("workload\tbase_self_ms\thead_self_ms\tratio_self\tdelta_self_pct\tratio_other\n")
        for w in rt_workloads:
            p = parse_pair_txt(out_dir / "ab/pair_runtime" / f"{w}.txt")
            f.write(
                f"{w}\t{p['base_self']:.3f}\t{p['head_self']:.3f}\t"
                f"{p['ratio_self']:.4f}\t{(p['ratio_self'] - 1.0) * 100.0:+.2f}%\t{p['ratio_other']:.4f}\n"
            )

    # 4. .text size + census IMM/IMM elimination summary
    text_rows = {}
    for line in (out_dir / "census/text_sizes.tsv").read_text().splitlines()[1:]:
        parts = line.split("\t")
        text_rows[parts[0]] = parts
    census_map = {
        "raddbg": "raddbg",
        "radbin": "radbin",
        "lnk": "lnk",
        "sqlite3": "sqlite3",
        "shell": "shell",
        "lua": "lua33",
        "musl": "musl1336",
    }
    with (sum_dir / "text_and_census.tsv").open("w") as f:
        f.write(
            "corpus\tobjs\tbase_text_B\thead_text_B\tdelta_text_B\tdelta_text_pct\t"
            "base_imm_imm\thead_imm_imm\tbase_binop_rec\thead_binop_rec\tdelta_binop_rec\n"
        )
        for c in ["raddbg", "radbin", "lnk", "sqlite3", "shell", "lua", "musl", "ctest", "fold64"]:
            tr = text_rows[c]
            if c in census_map:
                cn = census_map[c]
                jb = json.loads((out_dir / "census" / f"{cn}_base.json").read_text())
                jh = json.loads((out_dir / "census" / f"{cn}_head.json").read_text())
                bi = jb.get("rec_by_forms", {}).get("IMM/IMM", 0)
                hi = jh.get("rec_by_forms", {}).get("IMM/IMM", 0)
                bb = jb.get("rec_by_ev", {}).get("binop", 0)
                hb = jh.get("rec_by_ev", {}).get("binop", 0)
                f.write(
                    f"{c}\t{tr[1]}\t{tr[2]}\t{tr[3]}\t{tr[4]}\t{tr[5]}\t"
                    f"{bi}\t{hi}\t{bb}\t{hb}\t{hb - bb:+d}\n"
                )
            else:
                f.write(f"{c}\t{tr[1]}\t{tr[2]}\t{tr[3]}\t{tr[4]}\t{tr[5]}\t-\t-\t-\t-\t-\n")

    for fn in ("text_and_census.tsv", "ab_compile_3place.tsv", "perf_stages.tsv", "ab_runtime.tsv"):
        print(f"=== {fn} ===")
        print((sum_dir / fn).read_text())


if __name__ == "__main__":
    main()
