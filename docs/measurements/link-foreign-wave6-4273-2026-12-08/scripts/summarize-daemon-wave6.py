#!/usr/bin/env python3
import json
import math
import os
import statistics
import sys

D = os.path.expanduser("~/buster-fast-bench/4273-antigravity")

WORKLOADS = [
    ("hello_pie", "hello, PIE"),
    ("hello_static", "hello, static"),
    ("sqlite_o", "SQLite `-O2`"),
    ("sqlite_g", "SQLite `-O2 -g`"),
    ("raddbg", "RAD Debugger unit, `-O0 -g`"),
    ("synth_o", "512 C objects `-O2`"),
    ("synth_g", "512 C objects `-O2 -g`"),
    ("buster_self", "buster's 45 objects, static `-g`"),
    ("synthcpp_o", "128 C++ objects `-O2`"),
    ("synthcpp_g", "128 C++ objects `-O2 -g`"),
]

PEERS = ("bald", "wild", "mold", "lld")


def load_tsv_medians(path):
    rows = {}
    if not os.path.exists(path):
        return rows
    with open(path) as f:
        header = f.readline().rstrip("\n").split("\t")
        for line in f:
            p = dict(zip(header, line.rstrip("\n").split("\t")))
            k = p["name"].replace("_1t", "")
            rows.setdefault(k, []).append(float(p["wall_us"]) / 1000.0)
    return {k: statistics.median(v) for k, v in rows.items()}


def fmt(v):
    if v is None:
        return "fail"
    if v < 10:
        return f"{v:.3f}"
    if v < 100:
        return f"{v:.2f}"
    return f"{v:.1f}"


def fmt_x(num, den):
    if num is None or den is None or den <= 0:
        return "n/a"
    return f"{num / den:.1f}x"


def geomean(vals):
    valid = [v for v in vals if v is not None and v > 0]
    if not valid:
        return None
    return math.exp(sum(math.log(v) for v in valid) / len(valid))


def main():
    out_dir = os.path.join(D, "results", "wave6-daemon")
    os.makedirs(out_dir, exist_ok=True)
    lines = []

    for mode, heading in (("mt", "Default lanes (mt)"), ("1t", "One lane, CPU 2 (1t)")):
        lines.append(f"### {heading}\n")
        lines.append(
            "| Input | fastest cold peer | bald --inc exact | bald --inc grow | cold buster-ld | "
            "ldc seed | ldc warm0 | ldc touch1 | ldc edit1-exact | ldc edit1-grow | "
            "cold/exact | cold/grow | bald_inc/exact | bald_inc/grow |"
        )
        lines.append("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")

        rx_cold_exact = []
        rx_cold_grow = []
        rx_bald_exact = []
        rx_bald_grow = []
        rx_cold_warm = []
        rx_cold_touch = []

        for key, label in WORKLOADS:
            w5 = load_tsv_medians(os.path.join(D, "results", "wave5-own", f"{key}.{mode}.tsv"))
            w6 = load_tsv_medians(os.path.join(D, "results", "wave6-cold", f"{key}.{mode}.tsv"))
            jpath = os.path.join(D, "results", "wave6-daemon", f"{key}.{mode}.json")
            with open(jpath) as f:
                dm = json.load(f)["metrics"]

            peer_vals = [(w5[p], p) for p in PEERS if p in w5]
            best_peer_v, best_peer_n = min(peer_vals)
            cold_bld = w6.get("buster_ld")

            def gm(k):
                return dm.get(k, {}).get("median_ms")

            ldc_seed = gm("buster_ldc:seed")
            ldc_warm = gm("buster_ldc:warm0")
            ldc_touch = gm("buster_ldc:touch1")
            ldc_exact = gm("buster_ldc:edit1_exact")
            ldc_grow = gm("buster_ldc:edit1_grow")
            b_exact = gm("bald_inc:edit1_exact")
            b_grow = gm("bald_inc:edit1_grow")

            rx_cold_exact.append(best_peer_v / ldc_exact)
            rx_cold_grow.append(best_peer_v / ldc_grow)
            if b_exact is not None:
                rx_bald_exact.append(b_exact / ldc_exact)
            if b_grow is not None:
                rx_bald_grow.append(b_grow / ldc_grow)
            rx_cold_warm.append(best_peer_v / ldc_warm)
            rx_cold_touch.append(best_peer_v / ldc_touch)

            lines.append(
                f"| {label} | {best_peer_n} {fmt(best_peer_v)} | {fmt(b_exact)} | {fmt(b_grow)} | {fmt(cold_bld)} | "
                f"{fmt(ldc_seed)} | {fmt(ldc_warm)} | {fmt(ldc_touch)} | {fmt(ldc_exact)} | {fmt(ldc_grow)} | "
                f"{fmt_x(best_peer_v, ldc_exact)} | {fmt_x(best_peer_v, ldc_grow)} | "
                f"{fmt_x(b_exact, ldc_exact)} | {fmt_x(b_grow, ldc_grow)} |"
            )

        lines.append(
            f"| **Geomean speedup (all 10)** | | | | | | **{geomean(rx_cold_warm):.1f}x** (warm0) | "
            f"**{geomean(rx_cold_touch):.1f}x** (touch1) | | | **{geomean(rx_cold_exact):.1f}x** | "
            f"**{geomean(rx_cold_grow):.1f}x** | **{geomean(rx_bald_exact):.1f}x** | **{geomean(rx_bald_grow):.1f}x** |"
        )
        lines.append("")

        # Also buster-ldc vs buster-ld --socket startup overhead breakdown
        lines.append(f"#### {heading} — Client Overhead (`buster-ldc` vs `buster-ld --socket`)\n")
        lines.append("| Input | ldc warm0 | sock warm0 | ldc touch1 | sock touch1 | ldc exact | sock exact |")
        lines.append("| --- | ---: | ---: | ---: | ---: | ---: | ---: |")
        for key, label in WORKLOADS:
            jpath = os.path.join(D, "results", "wave6-daemon", f"{key}.{mode}.json")
            with open(jpath) as f:
                dm = json.load(f)["metrics"]
            def gm(k):
                return dm.get(k, {}).get("median_ms")
            lines.append(
                f"| {label} | {fmt(gm('buster_ldc:warm0'))} | {fmt(gm('buster_ld_sock:warm0'))} | "
                f"{fmt(gm('buster_ldc:touch1'))} | {fmt(gm('buster_ld_sock:touch1'))} | "
                f"{fmt(gm('buster_ldc:edit1_exact'))} | {fmt(gm('buster_ld_sock:edit1_exact'))} |"
            )
        lines.append("")

    report = "\n".join(lines)
    with open(os.path.join(out_dir, "summary.md"), "w") as f:
        f.write(report)
    print(report)


if __name__ == "__main__":
    main()
