#!/usr/bin/env python3
# Medians over rounds of perf stat -j -r results; rejects any multiplexed event.
import glob, json, os, re, statistics, sys
out = sys.argv[1]
evtag = sys.argv[2] if len(sys.argv) > 2 else "core"
data = {}
for p in sorted(glob.glob(f"{out}/stat_{evtag}_*.json")):
    m = re.match(rf"stat_{evtag}_(.+)_p(\d+)_(.+)_r(\d+)\.json", os.path.basename(p))
    c, pad, tag, r = m.group(1), int(m.group(2)), m.group(3), int(m.group(4))
    for line in open(p):
        line = line.strip()
        if not line.startswith("{"):
            continue
        o = json.loads(line)
        if "event" not in o:
            continue
        assert float(o.get("pcnt-running", 100.0)) == 100.0, (p, o)
        data.setdefault((c, pad), {}).setdefault(tag, {}).setdefault(o["event"], []).append(float(o["counter-value"]))
for (c, pad), arms in sorted(data.items()):
    base = arms.get("base")
    for tag, evs in arms.items():
        cells = []
        for ev, vals in evs.items():
            med = statistics.median(vals)
            cell = f"{ev}={med / 1e6:.3f}M[{min(vals) / 1e6:.3f}..{max(vals) / 1e6:.3f}]"
            if tag != "base" and base and ev in base:
                cell += f"({(med - statistics.median(base[ev])) / 1e6:+.3f})"
            cells.append(cell)
        print(f"{c}\tp{pad}\t{tag}\tn={len(next(iter(evs.values())))}\t" + "\t".join(cells))
