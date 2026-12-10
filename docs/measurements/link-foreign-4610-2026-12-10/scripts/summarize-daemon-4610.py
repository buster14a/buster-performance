#!/usr/bin/env python3
import argparse
import json
import math
import os
import sys

D_4610 = os.path.expanduser("~/buster-fast-bench/4610-antigravity")
D_4273 = os.path.expanduser("~/buster-fast-bench/4273-antigravity")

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

TARGETS = {
    ("buster_self", "touch1"): 0.25,
    ("raddbg", "touch1"): 0.25,
    ("synth_o", "edit1_exact"): 0.35,
    ("synth_o", "edit1_grow"): 0.35,
    ("synth_g", "edit1_exact"): 0.35,
    ("synth_g", "edit1_grow"): 0.35,
    ("synthcpp_o", "edit1_exact"): 0.35,
    ("synthcpp_o", "edit1_grow"): 0.35,
    ("synthcpp_g", "edit1_exact"): 0.50,
    ("synthcpp_g", "edit1_grow"): 0.50,
    ("buster_self", "edit1_exact"): 1.00,
    ("buster_self", "edit1_grow"): 1.00,
    ("raddbg", "edit1_exact"): 1.00,
    ("raddbg", "edit1_grow"): 1.00,
}


def load_json(path):
    if not os.path.exists(path):
        return None
    with open(path) as f:
        return json.load(f).get("metrics", {})


def gm(metrics, key):
    if not metrics:
        return None
    return metrics.get(key, {}).get("median_ms")


def fmt(v):
    if v is None:
        return "-"
    if v < 10:
        return f"{v:.3f}"
    if v < 100:
        return f"{v:.2f}"
    return f"{v:.1f}"


def fmt_x(num, den):
    if num is None or den is None or den <= 0:
        return "-"
    return f"{num / den:.2f}x"


def geomean(vals):
    valid = [v for v in vals if v is not None and v > 0]
    return math.exp(sum(math.log(v) for v in valid) / len(valid)) if valid else None


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--main-dir", default=os.path.join(D_4610, "results", "main"))
    p.add_argument("--cur-dir", default=os.path.join(D_4610, "results", "cur"))
    p.add_argument("--wave6-dir", default=os.path.join(D_4273, "results", "wave6-daemon"))
    args = p.parse_args()

    lines = []
    target_misses = []
    for mode, title in (("mt", "Default lanes (mt)"), ("1t", "One lane, CPU 2 (1t)")):
        lines.append(f"### {title}\n")
        lines.append(
            "| Input | main warm0 | cur warm0 | main touch1 | cur touch1 | touch1 x | "
            "main exact | cur exact | exact x | main grow | cur grow | grow x | bald exact | bald grow |"
        )
        lines.append("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
        sx_t, sx_e, sx_g = [], [], []
        for w, label in WORKLOADS:
            mm = load_json(os.path.join(args.main_dir, f"{w}.{mode}.json"))
            cm = load_json(os.path.join(args.cur_dir, f"{w}.{mode}.json"))
            wm = load_json(os.path.join(args.wave6_dir, f"{w}.{mode}.json"))
            if cm is None:
                continue
            mw = gm(mm, "buster_ldc:warm0")
            cw = gm(cm, "buster_ldc:warm0")
            mt_v = gm(mm, "buster_ldc:touch1")
            ct_v = gm(cm, "buster_ldc:touch1")
            me = gm(mm, "buster_ldc:edit1_exact")
            ce = gm(cm, "buster_ldc:edit1_exact")
            mg = gm(mm, "buster_ldc:edit1_grow")
            cg = gm(cm, "buster_ldc:edit1_grow")
            be = gm(cm, "bald_inc:edit1_exact") or gm(wm, "bald_inc:edit1_exact")
            bg = gm(cm, "bald_inc:edit1_grow") or gm(wm, "bald_inc:edit1_grow")

            if mt_v and ct_v:
                sx_t.append(mt_v / ct_v)
            if me and ce:
                sx_e.append(me / ce)
            if mg and cg:
                sx_g.append(mg / cg)

            lines.append(
                f"| {label} | {fmt(mw)} | {fmt(cw)} | {fmt(mt_v)} | {fmt(ct_v)} | {fmt_x(mt_v, ct_v)} | "
                f"{fmt(me)} | {fmt(ce)} | {fmt_x(me, ce)} | {fmt(mg)} | {fmt(cg)} | {fmt_x(mg, cg)} | "
                f"{fmt(be)} | {fmt(bg)} |"
            )
            if mode == "mt":
                for sc, val in (("touch1", ct_v), ("edit1_exact", ce), ("edit1_grow", cg)):
                    lim = TARGETS.get((w, sc))
                    if lim is not None and val is not None and val > lim:
                        target_misses.append(f"{w}.{sc}={val:.3f}ms > {lim:.3f}ms")
        lines.append(
            f"| **Geomean vs main** | | | | | **{fmt_x(geomean(sx_t), 1.0)}** | | | **{fmt_x(geomean(sx_e), 1.0)}** | | | **{fmt_x(geomean(sx_g), 1.0)}** | | |"
        )
        lines.append("")

    if target_misses:
        lines.append("TARGETS_MISSED: " + ", ".join(target_misses))
    else:
        lines.append("ALL_MT_TARGETS_MET")
    print("\n".join(lines))


if __name__ == "__main__":
    main()
