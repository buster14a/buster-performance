#!/usr/bin/env python3
"""Parse Sub-Gate 2C (#5307) 9700X batch-window & GNU Make logs and run calibrated replay_5307."""
import os, re, subprocess, sys
from collections import defaultdict

def q(vals):
    s = sorted(vals)
    n = len(s)
    return s[n // 2], s[n // 4], s[(3 * n) // 4], s[0], s[-1]

def parse_windows(path):
    rows = {}
    with open(path) as f:
        for line in f:
            line = line.strip()
            if not line.startswith("WIN "):
                continue
            m = re.match(
                r"^WIN (\S+) \| spawns (\d+) \| units (\d+) \| wall median ([0-9.]+) ms "
                r"\(q1 ([0-9.]+) q3 ([0-9.]+) min ([0-9.]+) max ([0-9.]+)\) "
                r"\| manifest_io ([0-9.]+) ms \| depfile_io ([0-9.]+) ms \| minflt ([0-9.]+)$",
                line
            )
            if m:
                rows[m.group(1)] = {
                    "spawns": int(m.group(2)),
                    "units": int(m.group(3)),
                    "wall": float(m.group(4)),
                    "q1": float(m.group(5)),
                    "q3": float(m.group(6)),
                    "man_ms": float(m.group(9)),
                    "dep_ms": float(m.group(10)),
                    "minflt": float(m.group(11)),
                }
    return rows

def parse_make(path):
    blocks = defaultdict(list)
    cur = None
    with open(path) as f:
        for line in f:
            line = line.strip()
            m = re.match(r"^=== MAKE (\S+) ===$", line)
            if m:
                cur = m.group(1)
                continue
            if line.startswith("=== VERIFY "):
                cur = None
                continue
            m2 = re.match(r"^elapsed_ms ([0-9.]+) minflt (\d+) majflt (\d+) rss_kib (\d+)$", line)
            if m2 and cur:
                blocks[cur].append(float(m2.group(1)))
    return blocks

def main():
    res_dir = sys.argv[1]
    scratch = sys.argv[2]

    wins = parse_windows(f"{res_dir}/batch_windows_9700x.txt")
    mks = parse_make(f"{res_dir}/gnu_make_9700x.txt")

    print("==================== 9700X MEASURED BATCH WINDOWS (buster-wf-cc) ====================")
    print(f"{'case':30s} | {'spawns':>6s} | {'units':>5s} | {'med ms':>8s} | {'Q1..Q3 ms':>17s} | {'man ms':>6s} | {'dep ms':>6s} | {'minflt':>8s} | {'vs W=1':>7s}")
    print("-" * 114)
    musl_w1 = wins.get("musl_uniform_W1_bare", {}).get("wall", 274.5)
    musl_w1_md = wins.get("musl_uniform_W1_man_dep", {}).get("wall", 276.0)
    lua_w1 = wins.get("lua_uniform_W1_bare", {}).get("wall", 24.25)
    lua_w1_md = wins.get("lua_uniform_W1_man_dep", {}).get("wall", 24.5)

    order = [
        "musl_uniform_W1_bare", "musl_uniform_W4_bare", "musl_uniform_W16_bare", "musl_uniform_W64_bare", "musl_uniform_Wall_bare",
        "musl_uniform_W1_man_dep", "musl_uniform_W4_man_dep", "musl_uniform_W16_man_dep", "musl_uniform_W64_man_dep", "musl_uniform_Wall_man_dep",
        "musl_5cohort_W4_bare", "musl_5cohort_W16_bare", "musl_5cohort_W64_bare", "musl_5cohort_Wall_bare",
        "musl_5cohort_W4_man_dep", "musl_5cohort_W16_man_dep", "musl_5cohort_W64_man_dep", "musl_5cohort_Wall_man_dep",
        "musl_1file_printf_bare", "musl_1file_printf_man_dep",
        "musl_1file_strlen_bare", "musl_1file_strlen_man_dep",
        "musl_1file_sin_bare", "musl_1file_sin_man_dep",
        "lua_uniform_W1_bare", "lua_uniform_W4_bare", "lua_uniform_W16_bare", "lua_uniform_Wall_bare",
        "lua_uniform_W1_man_dep", "lua_uniform_W4_man_dep", "lua_uniform_W16_man_dep", "lua_uniform_Wall_man_dep",
        "lua_2cohort_Wall_bare", "lua_2cohort_Wall_man_dep",
        "lua_1file_lapi_bare", "lua_1file_lapi_man_dep",
        "lua_1file_lvm_bare", "lua_1file_lvm_man_dep",
    ]
    for k in order:
        if k not in wins:
            continue
        r = wins[k]
        if k.startswith("musl_") and "1file" not in k:
            ref = musl_w1_md if "man_dep" in k else musl_w1
            sp = f"{ref / r['wall']:.2f}x"
        elif k.startswith("lua_") and "1file" not in k:
            ref = lua_w1_md if "man_dep" in k else lua_w1
            sp = f"{ref / r['wall']:.2f}x"
        else:
            sp = "-"
        print(f"{k:30s} | {r['spawns']:6d} | {r['units']:5d} | {r['wall']:8.3f} | {r['q1']:7.3f} .. {r['q3']:7.3f} | {r['man_ms']:6.3f} | {r['dep_ms']:6.3f} | {r['minflt']:8.0f} | {sp:>7s}")

    print("\n==================== 9700X REAL GNU MAKE 4.4.1 ($? STAMP VS TRADITIONAL) ====================")
    for k in [
        "lua33_trad_clean", "lua33_stamp_clean", "lua33_stamp_noop", "lua33_trad_1edit", "lua33_stamp_1edit",
        "musl1336_trad_clean", "musl1336_stamp_clean", "musl1336_stamp_noop", "musl1336_trad_1edit", "musl1336_stamp_1edit",
    ]:
        vals = mks.get(k, [])
        if len(vals) > 1:
            timed = vals[1:]  # drop round 0 warmup
            med, q1, q3, mn, mx = q(timed)
            print(f"  {k:24s}: med={med:8.3f} ms  Q1..Q3={q1:7.3f}..{q3:7.3f}  (n={len(timed)})")
    if "lua33_trad_clean" in mks and "lua33_stamp_clean" in mks:
        t_lua = q(mks["lua33_trad_clean"][1:])[0]
        s_lua = q(mks["lua33_stamp_clean"][1:])[0]
        print(f"  -> Lua 33 GNU Make $? clean speedup: {t_lua:.3f} -> {s_lua:.3f} ms = {t_lua/s_lua:.2f}x")
    if "musl1336_trad_clean" in mks and "musl1336_stamp_clean" in mks:
        t_musl = q(mks["musl1336_trad_clean"][1:])[0]
        s_musl = q(mks["musl1336_stamp_clean"][1:])[0]
        print(f"  -> musl 1,336 GNU Make $? clean speedup: {t_musl:.3f} -> {s_musl:.3f} ms = {t_musl/s_musl:.2f}x")

    # Build DAG TSVs and run replay_5307 with 9700X-calibrated cost parameters!
    gdir = f"{res_dir}/graphs"
    subprocess.run([
        "python3", f"{scratch}/build_graphs_2c.py",
        f"{scratch}/lua33.list", f"{scratch}/lua-5.4.8-src-Makefile",
        f"{scratch}/musl1336.list", f"{res_dir}/musl_hdr_summary.json", gdir
    ], check=True)

    # Calibrate affine cost model from measured 9700X W=1 and W=all:
    # musl: W=1 bare vs W=all bare
    m_w1 = wins["musl_uniform_W1_bare"]["wall"] * 1000.0
    m_wall = wins["musl_uniform_Wall_bare"]["wall"] * 1000.0
    m_spawn_us = (m_w1 - m_wall) / 1335.0
    m_unit_us = (m_wall - m_spawn_us) / 1336.0
    m_man_unit_us = wins["musl_uniform_Wall_man_dep"]["man_ms"] * 1000.0 / 1336.0
    m_dep_unit_us = wins["musl_uniform_Wall_man_dep"]["dep_ms"] * 1000.0 / 1336.0

    l_w1 = wins["lua_uniform_W1_bare"]["wall"] * 1000.0
    l_wall = wins["lua_uniform_Wall_bare"]["wall"] * 1000.0
    l_spawn_us = (l_w1 - l_wall) / 32.0
    l_unit_us = (l_wall - l_spawn_us) / 33.0
    l_man_unit_us = wins["lua_uniform_Wall_man_dep"]["man_ms"] * 1000.0 / 33.0
    l_dep_unit_us = wins["lua_uniform_Wall_man_dep"]["dep_ms"] * 1000.0 / 33.0

    # #5249 warm server client floor: 0.13 M cycles (~24 us at 5.4 GHz) no-libc client,
    # vs 0.26 M cycles (~48 us) buster-ldc reference. Report using 24 us optimistic no-libc floor!
    print(f"\nCalibrated 9700X cost parameters:")
    print(f"  musl: spawn={m_spawn_us:.2f} us/batch, unit_batch={m_unit_us:.2f} us/u, man={m_man_unit_us:.3f} us/u, dep={m_dep_unit_us:.3f} us/u")
    print(f"  Lua : spawn={l_spawn_us:.2f} us/batch, unit_batch={l_unit_us:.2f} us/u, man={l_man_unit_us:.3f} us/u, dep={l_dep_unit_us:.3f} us/u")

    for gname, params in [
        ("graph_musl1336_uniform.tsv",            [m_spawn_us, m_unit_us, 15.0, m_man_unit_us, m_dep_unit_us, 9183.0, 84639.0, 24.0]),
        ("graph_musl1336_5cohort.tsv",            [m_spawn_us, m_unit_us, 15.0, m_man_unit_us, m_dep_unit_us, 9183.0, 84639.0, 24.0]),
        ("graph_musl1336_full_static_and_pic.tsv",[m_spawn_us, m_unit_us, 15.0, m_man_unit_us, m_dep_unit_us, 9183.0, 84639.0, 24.0]),
        ("graph_lua33_uniform.tsv",               [l_spawn_us, l_unit_us, 15.0, l_man_unit_us, l_dep_unit_us, 4759.0, 7212.0, 24.0]),
        ("graph_lua33_2cohort.tsv",               [l_spawn_us, l_unit_us, 15.0, l_man_unit_us, l_dep_unit_us, 4759.0, 7212.0, 24.0]),
    ]:
        print(f"\n==================== OFFLINE DAG REPLAY: {gname} ====================")
        out = subprocess.check_output(
            [f"{scratch}/replay_5307", f"{gdir}/{gname}"] + [f"{p:.4f}" for p in params],
            text=True
        )
        print(out)
        with open(f"{res_dir}/replay_{gname[:-4]}.tsv", "w") as fh:
            fh.write(out)

if __name__ == "__main__":
    main()
