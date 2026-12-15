#!/usr/bin/env python3
"""Reproduce all summary tables from the committed raw 9700X logs."""
import os
import re
import statistics
import sys

REC = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAW = os.path.join(REC, "9700x")


def load_sections(log_path):
    sections = {}
    cur = None
    buf = []
    with open(log_path, "r") as f:
        for line in f:
            m = re.match(r"^=== (\S+) ===$", line.strip())
            if m:
                if cur is not None:
                    sections[cur] = "".join(buf)
                cur = m.group(1)
                buf = []
            else:
                buf.append(line)
        if cur is not None:
            sections[cur] = "".join(buf)
    return sections


stages_tot = {}
stages_body = {}
for name in ("sqlite", "shell", "raddbg"):
    txt = open(os.path.join(RAW, f"stages_{name}_plain.txt")).read()
    stages_tot[name] = float(re.search(r"uninstrumented_ref:.*?cycles=([\d.]+)M", txt).group(1))
    m2 = re.search(r"FUNC_BODY\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)", txt)
    stages_body[name] = (float(m2.group(1)), float(m2.group(5)))


def show_hw(title, log_name, passes):
    secs = load_sections(os.path.join(RAW, log_name))
    print(f"================ {title} ================")
    for name, reps in (("sqlite", 5), ("shell", 3), ("raddbg", 3)):
        print(f"\n-- {name} (compile={stages_tot[name]:.3f}M cyc, FUNC_BODY={stages_body[name][0]:.3f}M cyc / {stages_body[name][1]:.1f}K bmiss) --")
        for line in secs[f"{name}_o_1.txt"].splitlines():
            if line.startswith("units at depth 1:") or line.startswith("  excluded") or line.startswith("  cls_k") or line.startswith("    "):
                print(line)
        print(f"{'pass':<22} {'cyc_M':>7} {'range':>13} {'ins_M':>7} {'bm_K':>6} {'IPC':>5} {'cyc/o':>6} {'bm/o':>6} {'save_M':>7} {'%tot':>7} {'%body':>7} {'cyc/bm':>7} {'fn_sw':>6}")
        o_cyc = o_bm = None
        unrel = bad = 0
        for code, label in passes:
            cycs, inss, bms, fsw = [], [], [], []
            for r in range(1, reps + 1):
                txt = secs[f"{name}_{code}_{r}.txt"]
                mb = re.search(r"fn_sw=(\d+)\s+\(bad: (\d+)\)", txt)
                fsw.append(int(mb.group(1)))
                bad += int(mb.group(2))
                mc = re.search(r"counters,.*?cycles ([\d.]+)M\s+instructions ([\d.]+)M\s+branches ([\d.]+)M\s+mispredicts ([\d.]+)K\s+\(([^)]+)\)", txt)
                if mc.group(5) != "never multiplexed":
                    unrel += 1
                cycs.append(float(mc.group(1)))
                inss.append(float(mc.group(2)))
                bms.append(float(mc.group(4)))
            mc, mi, mbm, mf = statistics.median(cycs), statistics.median(inss), statistics.median(bms), int(statistics.median(fsw))
            if code == "o":
                o_cyc, o_bm = mc, mbm
            save = o_cyc - mc
            dbm = o_bm - mbm
            cpb = (save * 1000.0 / dbm) if abs(dbm) > 0.5 else 0.0
            print(f"{label:<22} {mc:7.3f} {min(cycs):6.3f}-{max(cycs):6.3f} {mi:7.3f} {mbm:6.1f} {mi/mc:5.2f} {mc/o_cyc:6.3f} {mbm/o_bm:6.3f} {save:+7.3f} {100*save/stages_tot[name]:+6.2f}% {100*save/stages_body[name][0]:+6.2f}% {cpb:7.1f} {mf:6d}")
        print(f"  unreliable={unrel}, bad_replay={bad}")


show_hw("STRICT (exact #5132 eligibility, indirect perm[i])", "strict.log", [
    ("o", "source order"), ("h", "shuffled"), ("s", "sorted by kinds"),
    ("c", "sorted kinds+class"), ("l", "sorted length+kinds"),
    ("r", "sorted roles+class"), ("w", "within-fn roles+cls"), ("b", "bucket 12-bit"),
])
print()
show_hw("UPPER BOUND (ALLOW_SLOTS=1, indirect perm[i])", "slots.log", [
    ("o", "source order"), ("h", "shuffled"), ("c", "sorted kinds+class"),
    ("r", "sorted roles+class"), ("w", "within-fn roles+cls"), ("b", "bucket 12-bit"),
])

print("\n================ L1 / TLB & ZEN 5 OP-CACHE / FE_NOOP (STRICT, indirect) ================")
l1_secs = load_sections(os.path.join(RAW, "l1_oc.log"))
for name in ("sqlite", "raddbg"):
    print(f"\n-- {name} --")
    print(f"{'pass':<22} {'L1D_ld_M':>9} {'L1D_ms_K':>9} {'L1I_ms_K':>9} {'dTLB_K':>8} | {'OC_ms_M':>8} {'FE_noop':>8} {'BE_stal':>8} {'ret_ops':>8}")
    for code, label in [("o", "source order"), ("c", "sorted kinds+class"), ("r", "sorted roles+class"), ("w", "within-fn roles+cls")]:
        g1 = [[], [], [], []]
        g2 = [[], [], [], []]
        unrel = 0
        for r in range(1, 4):
            m1 = re.search(r"counters_l1,.*?L1D_ld ([\d.]+)M\s+L1D_ms ([\d.]+)K\s+L1I_ms ([\d.]+)K\s+dTLB_ms ([\d.]+)K\s+\(([^)]+)\)", l1_secs[f"{name}_g1_{code}_{r}.txt"])
            if m1.group(5) != "never multiplexed":
                unrel += 1
            for k in range(4):
                g1[k].append(float(m1.group(k + 1)))
            m2 = re.search(r"counters_z5,.*?OC_ms ([\d.]+)M\s+FE_noop ([\d.]+)M\s+BE_stal ([\d.]+)M\s+ret_ops ([\d.]+)M\s+\(([^)]+)\)", l1_secs[f"{name}_g2_{code}_{r}.txt"])
            if m2.group(5) != "never multiplexed":
                unrel += 1
            for k in range(4):
                g2[k].append(float(m2.group(k + 1)))
        v1 = [statistics.median(x) for x in g1]
        v2 = [statistics.median(x) for x in g2]
        print(f"{label:<22} {v1[0]:9.3f} {v1[1]:9.1f} {v1[2]:9.1f} {v1[3]:8.1f} | {v2[0]:8.3f} {v2[1]:8.3f} {v2[2]:8.3f} {v2[3]:8.3f}  (unrel={unrel})")

pk_secs = load_sections(os.path.join(RAW, "pack.log"))
for as_flag, as_label in [(0, "STRICT"), (1, "ALLOW_SLOTS=1")]:
    print(f"\n================ WF_SU_PACK=1 ({as_label}, contiguous sorted jobs+stamps) ================")
    for name in ("sqlite", "raddbg"):
        print(f"\n-- {name} (compile={stages_tot[name]:.3f}M, body={stages_body[name][0]:.3f}M) --")
        print(f"{'pass':<14} {'cyc_M':>7} {'ins_M':>7} {'bm_K':>6} {'save_M':>7} {'%tot':>7} {'cyc/bm':>7} | {'L1D_ms':>7} {'L1I_ms':>7} | {'OC_ms':>6} {'FE_np':>7} {'BE_st':>7}")
        o_cyc = o_bm = None
        unrel = 0
        for code, label in [("o", "source"), ("c", "kinds+cls"), ("r", "roles+cls")]:
            g0, g1, g2 = [[], [], []], [[], []], [[], [], []]
            for r in range(1, 4):
                m0 = re.search(r"counters,.*?cycles ([\d.]+)M\s+instructions ([\d.]+)M\s+branches ([\d.]+)M\s+mispredicts ([\d.]+)K\s+\(([^)]+)\)", pk_secs[f"{name}_as{as_flag}_g0_{code}_{r}.txt"])
                if m0.group(5) != "never multiplexed": unrel += 1
                g0[0].append(float(m0.group(1))); g0[1].append(float(m0.group(2))); g0[2].append(float(m0.group(4)))
                m1 = re.search(r"counters_l1,.*?L1D_ld [\d.]+M\s+L1D_ms ([\d.]+)K\s+L1I_ms ([\d.]+)K\s+dTLB_ms [\d.]+K\s+\(([^)]+)\)", pk_secs[f"{name}_as{as_flag}_g1_{code}_{r}.txt"])
                if m1.group(3) != "never multiplexed": unrel += 1
                g1[0].append(float(m1.group(1))); g1[1].append(float(m1.group(2)))
                m2 = re.search(r"counters_z5,.*?OC_ms ([\d.]+)M\s+FE_noop ([\d.]+)M\s+BE_stal ([\d.]+)M\s+ret_ops [\d.]+M\s+\(([^)]+)\)", pk_secs[f"{name}_as{as_flag}_g2_{code}_{r}.txt"])
                if m2.group(4) != "never multiplexed": unrel += 1
                g2[0].append(float(m2.group(1))); g2[1].append(float(m2.group(2))); g2[2].append(float(m2.group(3)))
            mc, mi, mb = [statistics.median(x) for x in g0]
            l1d, l1i = [statistics.median(x) for x in g1]
            oc, fe, be = [statistics.median(x) for x in g2]
            if code == "o": o_cyc, o_bm = mc, mb
            save = o_cyc - mc; dbm = o_bm - mb
            cpb = (save * 1000.0 / dbm) if abs(dbm) > 0.5 else 0.0
            print(f"{label:<14} {mc:7.3f} {mi:7.3f} {mb:6.1f} {save:+7.3f} {100*save/stages_tot[name]:+6.2f}% {cpb:7.1f} | {l1d:7.1f} {l1i:7.1f} | {oc:6.3f} {fe:7.3f} {be:7.3f}")
        print(f"  unreliable={unrel}")

print("\n================ SYNTHETIC 3-ORDER BENCHMARK (48,000 stmts, 20 shapes) ================")
for v in ("sorted", "grouped", "shuffled"):
    txt = open(os.path.join(RAW, f"synth_stages_{v}.txt")).read()
    mref = re.search(r"uninstrumented_ref:\s+([\d.]+) ms/iter \| cycles=([\d.]+)M insns=([\d.]+)M ipc=([\d.]+) branches=([\d.]+)M bmiss=([\d.]+)K", txt)
    p1 = re.search(r"Pass 1.*?^FUNC_BODY\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)", txt, re.S | re.M)
    p2 = re.search(r"Pass 2.*?^FUNC_BODY\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)", txt, re.S | re.M)
    p3 = re.search(r"Pass 3.*?^FUNC_BODY\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)", txt, re.S | re.M)
    print(f"{v:<10}: total={mref.group(2)}M ({mref.group(1)}ms) | FUNC_BODY: cyc={p1.group(1)}M ins={p1.group(2)}M IPC={p1.group(3)} bm={p1.group(5)}K | L1D_ms={p2.group(2)}K L1I_ms={p2.group(3)}K | OC_ms={p3.group(1)}M FE_noop={p3.group(2)}M BE_stal={p3.group(3)}M")
