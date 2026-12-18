#!/usr/bin/env python3
"""Parse raw 9700X #5292 measurement outputs into audited TSVs and Markdown tables."""
import json
import os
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


def parse_perf_json(path: Path):
    out = {}
    for line in path.read_text().splitlines():
        line = line.strip()
        if not line:
            continue
        obj = json.loads(line)
        ev = obj["event"]
        pcnt = float(obj["pcnt-running"])
        rt = float(obj["event-runtime"])
        if pcnt < 99.5 or rt <= 0:
            raise RuntimeError(f"Bad PMC hygiene in {path}: {obj}")
        out[ev] = (float(obj["counter-value"]), pcnt)
    return out


def parse_stages_txt(path: Path):
    txt = path.read_text()
    m_ref = re.search(
        r"uninstrumented_ref:\s*([\d.]+)\s*ms/iter\s*\|\s*cycles=([\d.]+)M\s*insns=([\d.]+)M.*running=([\d.]+)%",
        txt,
    )
    ew = re.findall(r"^ELF_WRITE\s+(.*)$", txt, re.M)
    if not m_ref or len(ew) < 2:
        raise ValueError(f"Failed to parse stages {path}")
    p1 = ew[0].split()
    p2 = ew[1].split()
    return {
        "wall_ms": float(m_ref.group(1)),
        "tot_cyc_m": float(m_ref.group(2)),
        "tot_ins_m": float(m_ref.group(3)),
        "running_pct": float(m_ref.group(4)),
        "ew_cyc_m": float(p1[0]),
        "ew_ins_m": float(p1[1]),
        "ew_ipc": float(p1[2]),
        "ew_br_m": float(p1[3]),
        "ew_bmiss_k": float(p1[4]),
        "ew_l1d_k": float(p2[1]),
    }


def main():
    if len(sys.argv) != 3:
        print(f"usage: {sys.argv[0]} <out_dir> <summary_dir>", file=sys.stderr)
        sys.exit(2)
    out_dir = Path(sys.argv[1])
    sum_dir = Path(sys.argv[2])
    sum_dir.mkdir(parents=True, exist_ok=True)

    # 1. 3-placement compile-only A/B
    comp_corpora = ["raddbg", "radbin", "lnk", "sqlite3", "shell", "lua33", "musl1336"]
    comp_rows = {}
    with (sum_dir / "ab_compile_3place.tsv").open("w") as f:
        f.write("corpus\tp0_ratio\tp1040_ratio\tp2096_ratio\tmed3_ratio_self\tmed3_base_ms\tmed3_head_ms\tdelta_pct\tmed3_ratio_other\n")
        for c in comp_corpora:
            ps = [parse_pair_txt(out_dir / "ab/pair_compile" / f"{c}_p{p}.txt") for p in (0, 1040, 2096)]
            r_self = statistics.median([x["ratio_self"] for x in ps])
            r_other = statistics.median([x["ratio_other"] for x in ps])
            b_ms = statistics.median([x["base_self"] for x in ps])
            h_ms = statistics.median([x["head_self"] for x in ps])
            comp_rows[c] = (b_ms, h_ms, r_self, ps)
            f.write(
                f"{c}\t{ps[0]['ratio_self']:.4f}\t{ps[1]['ratio_self']:.4f}\t{ps[2]['ratio_self']:.4f}\t"
                f"{r_self:.4f}\t{b_ms:.3f}\t{h_ms:.3f}\t{(r_self - 1.0)*100.0:+.2f}%\t{r_other:.4f}\n"
            )

    # 2. --perf-stages 5 ELF_WRITE summary
    stg_corpora = ["sqlite3", "shell", "radbin", "lnk", "raddbg"]
    with (sum_dir / "perf_stages_elf_write.tsv").open("w") as f:
        f.write("corpus\tbase_ew_cyc_M\thead_ew_cyc_M\tdelta_ew_cyc_M\tpct_of_tot_cyc\tbase_ew_ins_M\thead_ew_ins_M\tdelta_ew_ins_K\tbase_bmiss_K\thead_bmiss_K\n")
        for c in stg_corpora:
            sb = parse_stages_txt(out_dir / "ab/stages" / f"{c}_base.txt")
            sh = parse_stages_txt(out_dir / "ab/stages" / f"{c}_head.txt")
            dcyc = sh["ew_cyc_m"] - sb["ew_cyc_m"]
            dins = (sh["ew_ins_m"] - sb["ew_ins_m"]) * 1000.0
            pct = (dcyc / sb["tot_cyc_m"]) * 100.0
            f.write(
                f"{c}\t{sb['ew_cyc_m']:.3f}\t{sh['ew_cyc_m']:.3f}\t{dcyc:+.3f}\t{pct:+.3f}%\t"
                f"{sb['ew_ins_m']:.3f}\t{sh['ew_ins_m']:.3f}\t{dins:+.1f}\t{sb['ew_bmiss_k']:.2f}\t{sh['ew_bmiss_k']:.2f}\n"
            )

    # 3. buster-ld link paired wall + PMC + compile+link end-to-end
    link_workloads = ["sqlite3_shell", "lua33", "radbin", "lnk", "raddbg"]
    with (sum_dir / "ab_link_and_e2e.tsv").open("w") as f:
        f.write(
            "workload\tbld_base_ms\tbld_head_ms\tbld_ratio\tbld_delta_pct\t"
            "bld_base_cycu_M\tbld_head_cycu_M\tbld_cycu_pct\t"
            "e2e_base_ms\te2e_head_ms\te2e_delta_ms\te2e_delta_pct\n"
        )
        for w in link_workloads:
            lp = parse_pair_txt(out_dir / "ab/pair_link" / f"bld_{w}.txt")
            pb = parse_perf_json(out_dir / "ab/pmc" / f"bld_{w}_base.json")
            ph = parse_perf_json(out_dir / "ab/pmc" / f"bld_{w}_head.json")
            cb_u = pb["cycles:u"][0] / 1e6
            ch_u = ph["cycles:u"][0] / 1e6
            cycu_pct = (ch_u / cb_u - 1.0) * 100.0
            if w == "sqlite3_shell":
                comp_b = comp_rows["sqlite3"][0] + comp_rows["shell"][0]
                comp_h = comp_rows["sqlite3"][1] + comp_rows["shell"][1]
            else:
                comp_b = comp_rows[w][0]
                comp_h = comp_rows[w][1]
            e2e_b = comp_b + lp["base_self"]
            e2e_h = comp_h + lp["head_self"]
            e2e_d = e2e_h - e2e_b
            e2e_pct = (e2e_h / e2e_b - 1.0) * 100.0
            f.write(
                f"{w}\t{lp['base_self']:.3f}\t{lp['head_self']:.3f}\t{lp['ratio_self']:.4f}\t{(lp['ratio_self']-1.0)*100.0:+.2f}%\t"
                f"{cb_u:.3f}\t{ch_u:.3f}\t{cycu_pct:+.2f}%\t"
                f"{e2e_b:.3f}\t{e2e_h:.3f}\t{e2e_d:+.3f}\t{e2e_pct:+.2f}%\n"
            )

    # 4. External linkers (ld.bfd & lld)
    with (sum_dir / "ab_ext_linkers.tsv").open("w") as f:
        f.write("linker\tworkload\tbase_ms\thead_ms\tratio_self\tdelta_pct\n")
        for ld in ("bfd", "lld"):
            for w in ("sqlite3_shell", "raddbg"):
                lp = parse_pair_txt(out_dir / "ab/pair_link" / f"{ld}_{w}.txt")
                f.write(
                    f"{ld}\t{w}\t{lp['base_self']:.3f}\t{lp['head_self']:.3f}\t{lp['ratio_self']:.4f}\t{(lp['ratio_self']-1.0)*100.0:+.2f}%\n"
                )

    for fn in ("ab_compile_3place.tsv", "perf_stages_elf_write.tsv", "ab_link_and_e2e.tsv", "ab_ext_linkers.tsv"):
        print(f"=== {fn} ===")
        print((sum_dir / fn).read_text())


if __name__ == "__main__":
    main()
