#!/usr/bin/env python3
# summarize.py RESULTS: the tables of buster#4191's measurement from run.sh's raw results (stages, profile, hand-over,
# quality), as README.md quotes them. Reads only; prints to stdout.
import glob, gzip, os, re, statistics, sys

R = sys.argv[1]
LUA = "lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua".split()
STAGES = ["preprocess", "parse", "check-input", "check-expressions", "check-declarations", "static-data", "check-program", "select", "lower", "tier0", "lanes"]

def stages(path):
    result = {}
    for line in open(path, errors="replace"):
        f = line.rstrip("\n").split("\t")
        if f[0] == "time-stage" and f[1] != "stage":
            result[f[1]] = float(f[2])
    return result

def medians(paths):
    runs = [stages(p) for p in paths]
    keys = runs[0].keys()
    return {k: statistics.median(r[k] for r in runs) for k in keys}

def row(name, values, fmt="%16.2f"):
    print("%-22s" % name + "".join(fmt % v for v in values))

def table(title, configs, per_config):
    print(title)
    print("%-22s" % "stage" + "".join("%16s" % c for c in configs))
    for s in STAGES:
        row(s, [per_config[c].get(s, 0.0) for c in configs])
    row("the rest", [per_config[c]["total"] - sum(per_config[c].get(s, 0.0) for s in STAGES) for c in configs])
    row("total", [per_config[c]["total"] for c in configs])
    print()

# sqlite3.c
sq = ["tape", "tier0-1", "tier1-nolife-1", "tier1-1", "tier0-n", "tier1-nolife-n", "tier1-n"]
per = {c: medians(sorted(glob.glob("%s/stages/sqlite/%s/stages.*.txt" % (R, c)))) for c in sq}
table("sqlite3.c, a compile's stages in ms (median of 7 runs; NAME-1 one lane on CPU 2, NAME-n the driver's 8 lanes)", sq, per)
print("sqlite3.c, check-program, each run's ms")
for c in sq[1:]:
    print("%-18s" % c + " ".join("%.2f" % stages(p)["check-program"] for p in sorted(glob.glob("%s/stages/sqlite/%s/stages.*.txt" % (R, c)))))
print()
print("sqlite3.c, whole processes (perf stat -r 11): task-clock ms, user cycles M, user instructions M, kernel cycles M")
for c in sq:
    v = {}
    for line in open("%s/stages/sqlite/%s/perf.csv" % (R, c)):
        f = line.split(",")
        if len(f) > 3 and f[2] in ("task-clock", "cycles:u", "instructions:u", "cycles:k"):
            v[f[2]] = (float(f[0]), f[3])
    print("%-18s %9.2f (%s) %10.2f (%s) %10.2f %9.2f (%s)" % (c, v["task-clock"][0], v["task-clock"][1], v["cycles:u"][0] / 1e6, v["cycles:u"][1], v["instructions:u"][0] / 1e6, v["cycles:k"][0] / 1e6, v["cycles:k"][1]))
print()

# Lua
lu = ["tape", "tier0-1", "tier1-nolife-1", "tier1-1"]
per = {}
for c in lu:
    total = {}
    for u in LUA:
        m = medians(sorted(glob.glob("%s/stages/lua/%s/%s.*.txt" % (R, c, u))))
        for k, v in m.items():
            total[k] = total.get(k, 0.0) + v
    per[c] = total
table("Lua 5.4.8's 33 units, the sum of each unit's median stage in ms (5 runs a unit, one lane on CPU 2)", lu, per)

# The profile
def symbols(name):
    d = {}
    total = 0
    for line in open("%s/profile/%s.symbols.txt" % (R, name)):
        m = re.match(r"\s+[\d.]+%\s+(\d+)\s+\[.\]\s+(\S+)", line)
        if m:
            d[m.group(2)] = int(m.group(1))
        m = re.match(r"# Event count \(approx\.\): (\d+)", line)
        if m:
            total = int(m.group(1))
    return d, total
pc = ["tier0-1", "tier1-nolife-1", "tier1-1"]
prof = {c: symbols(c) for c in pc}
k = 400009 / 30 / 1e6
print("sqlite3.c on one lane, user cycles by symbol (perf record -c 400009 over 30 compiles; M cycles a compile)")
print("%-52s" % "symbol" + "".join("%15s" % c for c in pc))
print("%-52s" % "all samples" + "".join("%15.1f" % (prof[c][1] / 30 / 1e6) for c in pc))
def family(prefixes):
    return [sum(v for s, v in prof[c][0].items() if any(s.startswith(p) for p in prefixes)) * k for c in pc]
for name, prefixes in [("check_program_lifetime_* (the blocks' lifetimes)", ["check_program_lifetime_"]), ("check_lower_lifetime", ["check_lower_lifetime"]),
                       ("check_tier1_* (the unit's passes)", ["check_tier1_"]), ("check_program_emit_*", ["check_program_emit"]),
                       ("check_program_* but the two above", ["check_program_"]), ("check_lower_* but lifetime", ["check_lower_"]), ("check_control_*", ["check_control_"]),
                       ("check_input_*, check_action_*, check_graph_*", ["check_input_", "check_action_", "check_graph_"]),
                       ("tier1_*", ["tier1_"]), ("ir_*, ssa_*, dominators_*, dataflow_*", ["ir_", "ssa_", "dominators_", "dataflow_"]), ("tier0_*", ["tier0_"])]:
    v = family(prefixes)
    if name.startswith("check_program_* but"):
        a = family(["check_program_lifetime_"]); b = family(["check_program_emit"]); v = [v[i] - a[i] - b[i] for i in range(3)]
    if name.startswith("check_lower_* but"):
        a = family(["check_lower_lifetime"]); v = [v[i] - a[i] for i in range(3)]
    print("%-52s" % name + "".join("%15.1f" % x for x in v))
print()
print("the checker's symbols that differ by 1 M cycles a compile or more between two of them")
syms = set()
for c in pc:
    syms |= set(prof[c][0])
rows = [(s, [prof[c][0].get(s, 0) * k for c in pc]) for s in syms if s.startswith("check_")]
for s, v in sorted(rows, key=lambda r: -(max(r[1]) - min(r[1]))):
    if max(v) - min(v) >= 1.0:
        print("%-52s" % s.replace(".buster_split", "") + "".join("%15.1f" % x for x in v))
print()

# The hand-over: what an object holds besides its functions' code.
def census(prefix):
    sections = {}
    for line in open(prefix + ".sections", errors="replace"):
        m = re.match(r"\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+\S+\s+\S+\s+([0-9a-f]+)\s", line)
        if m and m.group(1) != "NULL":
            sections[m.group(1)] = int(m.group(3), 16)
    kinds = {}
    for line in open(prefix + ".symbols", errors="replace"):
        f = line.split()
        if len(f) >= 7 and f[0].rstrip(":").isdigit() and f[3] in ("FUNC", "OBJECT", "NOTYPE", "TLS", "COMMON", "SECTION", "FILE"):
            defined = "undefined" if f[6] == "UND" else "common" if f[6] == "COM" else "defined"
            key = "%s %s %s %s" % (f[3], f[4], f[5], defined)
            if f[3] in ("SECTION", "FILE") or (f[3] == "NOTYPE" and f[6] == "UND" and len(f) < 8):
                continue
            kinds[key] = kinds.get(key, 0) + 1
    relocations = {}
    section = None
    for line in gzip.open(prefix + ".relocations.gz", "rt", errors="replace"):
        m = re.match(r"Relocation section '(\S+)'", line)
        if m:
            section = m.group(1)
        f = line.split()
        if len(f) >= 3 and f[2].startswith("R_X86_64_"):
            key = (section, f[2])
            relocations[key] = relocations.get(key, 0) + 1
    return sections, kinds, relocations

def add(into, d):
    for key, v in d.items():
        into[key] = into.get(key, 0) + v

def handover(title, corpus, units):
    print(title)
    total = {c: ({}, {}, {}) for c in ("tape", "tier0", "tier1")}
    left = []
    for u in units:
        bails = "%s/handover/%s/%s.tape.bails" % (R, corpus, u)
        if os.path.exists(bails) and os.path.getsize(bails) > 0:
            left.append("%s: %s" % (u, open(bails).read().split("\t")[0]))
        for c in total:
            s, y, r = census("%s/handover/%s/%s.%s" % (R, corpus, u, c))
            add(total[c][0], s); add(total[c][1], y); add(total[c][2], r)
    print("units the tape path left: %d of %d%s" % (len(left), len(units), "".join("\n  " + x for x in left)))
    for index, what in ((1, "symbols (type, binding, visibility, defined or not)"), (0, "sections' bytes"), (2, "relocations (their section, type)")):
        keys = sorted(set().union(*[total[c][index].keys() for c in total]), key=str)
        print("%-58s%10s%10s%10s" % (what, "tape", "tier0", "tier1"))
        for key in keys:
            name = key if isinstance(key, str) else "%s %s" % key
            print("  %-56s%10d%10d%10d" % (name, total["tape"][index].get(key, 0), total["tier0"][index].get(key, 0), total["tier1"][index].get(key, 0)))
    attributes = {}
    for u in units:
        for line in open("%s/handover/%s/%s.attributes" % (R, corpus, u), errors="replace"):
            f = line.strip().split(" ", 1)
            if len(f) == 2:
                name = re.sub(r"\s*\(\s*", "(", re.sub(r"__(\w+?)__", r"\1", f[1].replace(" ", "")))
                name = re.sub(r"\(\d[\d,]*\)", "(N)", name)
                attributes[name] = attributes.get(name, 0) + int(f[0])
    print("spellings in the units' preprocessed text (each unit's headers counted with it)")
    for name, n in sorted(attributes.items(), key=lambda kv: -kv[1]):
        print("  %8d %s" % (n, name))
    print()

handover("the hand-over, sqlite3.c", "sqlite", ["sqlite3"])
handover("the hand-over, speedtest1's unity file (sqlite3.c and speedtest1.c)", "sqlite", ["speedtest1-unity"])
handover("the hand-over, Lua 5.4.8's 33 units", "lua", LUA)

print("--tier1-report, sqlite3.c")
for line in open("%s/handover/sqlite/sqlite3.tier1.stderr" % R, errors="replace"):
    if line.startswith("tier1"):
        f = line.rstrip("\n").split("\t")
        print("  " + f[0] + ": " + " ".join(x for x in f[1:] if not x.endswith("=0")))
print()

# speedtest1
print("speedtest1 by --tier1's code with and without the lifetimes (11 rounds in rotation on CPU 2 after a warm-up round; ms)")
for c in ("tier1", "tier1-nolife"):
    walls = []
    cycles = []
    for r in range(1, 12):
        text = open("%s/quality/%s.%d.wall" % (R, c, r)).read()
        m = re.search(r"wall_ns (\d+)", text)
        walls.append(int(m.group(1)) / 1e6 if m else float("nan"))
        for line in open("%s/quality/%s.%d.perf" % (R, c, r)):
            f = line.split(",")
            if len(f) > 3 and f[2] == "cycles:u":
                cycles.append(float(f[0]) / 1e6)
    print("%-14s median %8.2f ms  min %8.2f  max %8.2f  user cycles median %9.1f M" % (c, statistics.median(walls), min(walls), max(walls), statistics.median(cycles)))
