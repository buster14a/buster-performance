import sys, glob, statistics, re
d = sys.argv[1]
data = {}
for f in glob.glob(f"{d}/*.txt"):
    v, s, r = re.search(r"/(base|fix2)-(\d+)-(\d+)\.txt", f).groups()
    i = 0
    for line in open(f):
        m = re.search(r"references, (.*?)\s+([\d.]+) ns a block \(sum (\w+)\)", line)
        if m:
            data.setdefault((i, m.group(1).strip()), {})[(v, int(s), int(r))] = float(m.group(2))
            i += 1
rounds = sorted({k[2] for row in data.values() for k in row})
def pairs(row, shift_of_fix):
    out = []
    for s in (0, 16, 32, 48):
        for r in rounds:
            b = row.get(("base", s, r)); x = row.get(("fix2", shift_of_fix(s), r))
            if b and x: out.append(x / b)
    return out
print("row | same padding: median, min-max | same line position (fix2 at padding+32 mod 64)")
summ = {"same": [], "line": []}
for key in sorted(data):
    row = data[key]
    a = pairs(row, lambda s: s); b = pairs(row, lambda s: (s + 32) % 64)
    first = [row[k] for k in row if k[0] == "base"]; firstx = [row[k] for k in row if k[0] == "fix2"]
    extra = ""
    if key[0] == 0:
        extra = f" base runs >14 ns: {sum(1 for t in first if t > 14)}/{len(first)}, fix2: {sum(1 for t in firstx if t > 14)}/{len(firstx)}"
    else:
        summ["same"].append(statistics.median(a)); summ["line"].append(statistics.median(b))
    print(f"{key[0]:2d} {key[1][:48]:48s} {statistics.median(a):.3f} {min(a):.3f}-{max(a):.3f} | {statistics.median(b):.3f} {min(b):.3f}-{max(b):.3f}{extra}")
for k, v in summ.items():
    print(k, "rows after the first: medians", round(min(v), 3), "to", round(max(v), 3))
