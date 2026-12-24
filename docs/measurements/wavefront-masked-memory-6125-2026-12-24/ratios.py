# exact.py RESULTS...: each cell's ratio without rounding: the mean of the copies' after-itself medians, (head + head-again) over (main + main-again)
import sys, glob, os, statistics, re
for d in sys.argv[1:]:
    for f in sorted(glob.glob(d + "/raw/*.raw")):
        s = {}
        for l in open(f):
            p = dict(x.split("=", 1) for x in l.split() if "=" in x)
            if l.split()[0] in ("sample", "run", "round") or ("state" in p and not l.startswith(("first", "warmup"))):
                if p.get("state") == "self": s.setdefault((p["label"], p["copy"]), []).append(int(p["wall_ns"]))
        arm = {}
        for (l, c), v in s.items(): arm.setdefault(l, []).append(statistics.median(v))
        m = {l: sum(v) / len(v) for l, v in arm.items()}
        r = (m["head"] + m["head-again"]) / (m["main"] + m["main-again"])
        print(f"{os.path.basename(f)[:-4]:14s} {r:.6f}  copies {' '.join(f'{l}:' + ','.join(f'{x / m['main']:.4f}' for x in v) for l, v in arm.items())}")
