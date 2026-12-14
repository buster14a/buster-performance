import sys, glob, statistics, re
d = sys.argv[1]
rows = {}
sums = {}
V = sys.argv[2] if len(sys.argv) > 2 else "fix"
for v in ("base", V):
    for f in sorted(glob.glob(f"{d}/{v}-*.txt")):
        r = int(re.search(r"-(\d+)\.txt", f).group(1))
        i = 0
        for line in open(f):
            m = re.search(r"references, (.*?)\s+([\d.]+) ns a block \(sum (\w+)\)", line)
            if m:
                key = (i, m.group(1).strip())
                rows.setdefault(key, {}).setdefault(v, {})[r] = float(m.group(2))
                sums.setdefault(key, set()).add(m.group(3))
                i += 1
lo, hi = 9, 0
for key in sorted(rows):
    b, x = rows[key]["base"], rows[key][V]
    ratios = [x[r] / b[r] for r in b if r in x]
    med = statistics.median(ratios)
    print(f"{key[0]:2d} {key[1][:60]:60s} base {statistics.median(b.values()):8.3f} fix {statistics.median(x.values()):8.3f} pairs' median {med:.3f} sums {len(sums[key])}")
    if key[0] > 0:
        lo, hi = min(lo, med), max(hi, med)
print("rows after the first: pairs' medians", lo, "to", hi)
