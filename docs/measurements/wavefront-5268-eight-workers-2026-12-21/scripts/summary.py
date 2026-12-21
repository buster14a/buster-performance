#!/usr/bin/env python3
# summary.py TABLES: prints the record's Markdown tables from the reduced tables (reduce.py's output), so the README's
# figures are copied from one place. Per compile; M is millions.
import csv
import os
import sys

T = sys.argv[1]
SOURCE_BYTES = 9507037
TOKENS = 671739


def load(name):
    path = os.path.join(T, name + ".tsv")
    if not os.path.exists(path):
        return {}
    with open(path) as f:
        return {r["label"]: r for r in csv.DictReader(f, delimiter="\t")}


def num(row, key):
    value = row.get(key, "")
    return float(value) if value not in ("", None) else float("nan")


def basic(row, warm):
    out = {}
    out["workers"] = int(row["workers"])
    out["ms"] = num(row, "report_ms") if warm else num(row, "wall_ms")
    out["user"] = num(row, "cycles:u") / 1e6
    out["kernel"] = num(row, "cycles:k") / 1e6
    out["total"] = out["user"] + out["kernel"]
    out["ghz"] = num(row, "ghz")
    out["busy"] = num(row, "busy_ms")
    out["faults"] = num(row, "minor_faults")
    out["read"] = num(row, "dram_read_mb")
    out["write"] = num(row, "dram_write_mb")
    out["gbs"] = num(row, "dram_gb_per_s")
    out["bus"] = num(row, "bus_window")
    out["watts"] = num(row, "watts_window")
    out["mbs"] = num(row, "mb_per_s")
    out["iu"] = num(row, "instructions:u") / 1e6
    out["ik"] = num(row, "instructions:k") / 1e6
    out["rounds"] = row["rounds"]
    return out


def scaling_table(title, table, warm, pairs):
    print(f"### {title}\n")
    print("| cohort | workers | ms a compile | user M | kernel M | cycles M | GHz | faults | MB/s | DRAM read + write MB | GB/s | bus | W | wall scaling | cycle scaling |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    for base_label, labels in pairs:
        if base_label not in table:
            continue
        base = basic(table[base_label], warm)
        for label in [base_label] + labels:
            if label not in table:
                continue
            r = basic(table[label], warm)
            wall = r["workers"] * base["ms"] / r["ms"]
            cyc = r["workers"] * base["total"] / r["total"]
            print(f"| `{label}` | {r['workers']} | {r['ms']:.3f} | {r['user']:.2f} | {r['kernel']:.2f} | {r['total']:.2f} | {r['ghz']:.3f} | {r['faults']:.0f} | {r['mbs']:,.0f} | {r['read']:.1f} + {r['write']:.1f} | {r['gbs']:.1f} | {100 * r['bus']:.0f}% | {r['watts']:.1f} | {wall:.2f} | {cyc:.2f} |")
    print()


def identity_table(rows):
    print("| from | to | cycles | frequency | time outside the compile | product | measured ms ratio |")
    print("| --- | --- | ---: | ---: | ---: | ---: | ---: |")
    for table, warm, a, b in rows:
        if a not in table or b not in table:
            continue
        x = basic(table[a], warm)
        y = basic(table[b], warm)
        cycles = y["total"] / x["total"]
        freq = x["ghz"] / y["ghz"]
        busy_x = x["total"] / x["ghz"] / 1e3
        busy_y = y["total"] / y["ghz"] / 1e3
        off = (y["ms"] / busy_y) / (x["ms"] / busy_x)
        print(f"| `{a}` | `{b}` | {cycles:.4f} | {freq:.4f} | {off:.4f} | {cycles * freq * off:.4f} | {y['ms'] / x['ms']:.4f} |")
    print()


def counters_table(title, lat, mem, td, labels):
    print(f"### {title}\n")
    print("| cohort | user cycles M | backend-stalled slots M | frontend-stalled slots M | dispatched ops M | retired ops M | cycles with a load pending M | L1 demand fills from L3 K | from memory K | L2 fills from memory, user K | kernel K | prefetch fills from memory K | mispredicts K |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    for label in labels:
        a = lat.get(label)
        m = mem.get(label)
        t = td.get(label)
        cell = lambda row, key, scale: f"{num(row, key) / scale:.2f}" if row else "-"
        print(f"| `{label}` | {cell(t or a, 'clk:u', 1e6)} | {cell(t, 'backend_slots:u', 1e6)} | {cell(t, 'frontend_slots:u', 1e6)} | {cell(t, 'dispatched:u', 1e6)} | {cell(t, 'retired_ops:u', 1e6)} | {cell(a, 'load_not_complete:u', 1e6)} | {cell(a, 'l1_fills_l3:u', 1e3)} | {cell(a, 'l1_fills_dram:u', 1e3)} | {cell(m, 'l2_dram:u', 1e3)} | {cell(m, 'l2_dram:k', 1e3)} | {cell(m, 'pf_fills_dram:u', 1e3)} | {cell(m, 'mispredicts:u', 1e3)} |")
    print()


def stages_table(wanted):
    path = os.path.join(T, "warm-stages.tsv")
    with open(path) as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    names = ["read", "lex", "intern", "pp", "struct", "lower+enc", "elf+write"]
    print("| cohort | " + " | ".join(names) + " | sum |")
    print("| --- | " + " | ".join("---:" for _ in names) + " | ---: |")
    for group, label in wanted:
        found = [r for r in rows if r["group"] == group and r["set"] == "basic" and r["label"] == label]
        if not found:
            continue
        values = [float(found[0][n]) for n in names]
        print(f"| `{label}` | " + " | ".join(f"{v:.3f}" for v in values) + f" | {sum(values):.3f} |")
    print()


cold = load("cold-basic")
warm = load("warm-basic")
priv = load("priv-basic")
tile = load("tile-basic")
ab = load("ab-basic")
print(f"<!-- generated by scripts/summary.py from tables/; {SOURCE_BYTES} source bytes, {TOKENS} tokens a compile -->\n")
scaling_table("A process a compile, the eight on one file (`buster-wf-cc`)", cold, False, [("c.thp.w1", ["c.thp.w1b", "c.thp.w2", "c.thp.w4", "c.thp.w8"]), ("c.nothp.w1", ["c.nothp.w1b", "c.nothp.w2", "c.nothp.w4", "c.nothp.w8"])])
scaling_table("One warm engine a worker, the eight on one file (`buster-wf --bench-warm`)", warm, True, [("m.thp.w1", ["m.thp.w1b", "m.thp.w2", "m.thp.w4", "m.thp.w8"]), ("m.nothp.w1", ["m.nothp.w8"]), ("n.thp.w1", ["n.thp.w8"])])
print("### A copy of the file a worker\n")
print("| cohort | workers | ms a compile | user M | kernel M | cycles M | GHz | faults | MB/s | DRAM read + write MB | GB/s | bus | W | wall scaling | cycle scaling |")
print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
for base_label, label, is_warm in [("pc.thp.w1", "pc.thp.w1", False), ("pc.thp.w1", "pc.thp.w8", False), ("pc.nothp.w1", "pc.nothp.w1", False), ("pc.nothp.w1", "pc.nothp.w8", False), ("pm.thp.w1", "pm.thp.w1", True), ("pm.thp.w1", "pm.thp.w8", True), ("pn.thp.w1", "pn.thp.w1", True), ("pn.thp.w1", "pn.thp.w8", True)]:
    if label not in priv:
        continue
    base = basic(priv[base_label], is_warm)
    r = basic(priv[label], is_warm)
    print(f"| `{label}` | {r['workers']} | {r['ms']:.3f} | {r['user']:.2f} | {r['kernel']:.2f} | {r['total']:.2f} | {r['ghz']:.3f} | {r['faults']:.0f} | {r['mbs']:,.0f} | {r['read']:.1f} + {r['write']:.1f} | {r['gbs']:.1f} | {100 * r['bus']:.0f}% | {r['watts']:.1f} | {r['workers'] * base['ms'] / r['ms']:.2f} | {r['workers'] * base['total'] / r['total']:.2f} |")
print()
scaling_table("Tile size (warm engine, own copy, object to `/dev/null`)", tile, True, [("t8.thp.w1", ["t8.thp.w8"]), ("t16.thp.w1", ["t16.thp.w8"]), ("t24.thp.w1", ["t24.thp.w8"]), ("t98.thp.w1", ["t98.thp.w8"])])
if ab:
    scaling_table("The source range's page policy after a warm reset (`a` as main, `b` marked again)", ab, True, [("a.thp.w1", ["a.thp.w8"]), ("b.thp.w1", ["b.thp.w8"])])
print("### What the time ratio is made of\n")
identity_table([(cold, False, "c.thp.w1", "c.thp.w8"), (cold, False, "c.nothp.w1", "c.nothp.w8"), (warm, True, "m.thp.w1", "m.thp.w8"), (warm, True, "m.nothp.w1", "m.nothp.w8"), (warm, True, "n.thp.w1", "n.thp.w8"), (priv, False, "pc.thp.w1", "pc.thp.w8"), (priv, True, "pm.thp.w1", "pm.thp.w8"), (priv, True, "pn.thp.w1", "pn.thp.w8"), (ab, True, "a.thp.w1", "a.thp.w8"), (ab, True, "b.thp.w1", "b.thp.w8")])
counters_table("Cache and pipeline counters, user mode", load("cold-lat"), load("cold-mem"), load("cold-td"), ["c.thp.w1", "c.thp.w2", "c.thp.w4", "c.thp.w8", "c.nothp.w1", "c.nothp.w8"])
counters_table("The same, warm engines", load("warm-lat"), load("warm-mem"), load("warm-td"), ["m.thp.w1", "m.thp.w2", "m.thp.w4", "m.thp.w8", "m.nothp.w1", "m.nothp.w8", "n.thp.w1", "n.thp.w8"])
counters_table("The same, a copy of the file a worker", load("priv-lat"), load("priv-mem"), {}, ["pc.thp.w1", "pc.thp.w8", "pc.nothp.w8", "pm.thp.w1", "pm.thp.w8", "pn.thp.w1", "pn.thp.w8"])
print("### Stage times of the warm engines (ms a compile, the driver's own report, median over workers and rounds)\n")
stages_table([("warm", "m.thp.w1"), ("warm", "m.thp.w2"), ("warm", "m.thp.w4"), ("warm", "m.thp.w8"), ("warm", "m.nothp.w8"), ("warm", "n.thp.w8"), ("priv", "pm.thp.w8"), ("priv", "pn.thp.w8"), ("ab", "a.thp.w1"), ("ab", "b.thp.w1"), ("ab", "a.thp.w8"), ("ab", "b.thp.w8")])
