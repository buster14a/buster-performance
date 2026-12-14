import sys, subprocess, collections
binary, path = sys.argv[1], sys.argv[2]
names = {1: "shape", 2: "rows", 3: "cfg", 4: "dominance", 5: "joins", 6: "dominators", 8: "liveness", 9: "prepare_cfg", 10: "verify_path", 11: "uses"}
rows = [line.split() for line in open(path) if not line.startswith("C")]
agg = collections.defaultdict(lambda: [0, 0, 0])
for r in rows:
    k = (int(r[0]), r[1])
    agg[k][0] += int(r[2]); agg[k][1] += int(r[3]); agg[k][2] += int(r[4])
addresses = sorted({k[1] for k in agg})
where = {}
for a in addresses:
    o = subprocess.run(["addr2line", "-i", "-f", "-e", binary, "0x%x" % (int(a, 16) - 1)], capture_output=True, text=True).stdout.strip().split("\n")
    chain = []
    for j in range(0, len(o) - 1, 2):
        chain.append("%s:%s" % (o[j], o[j + 1].split("/")[-1].split(" ")[0]))
    where[a] = " < ".join(chain[:4])
total = collections.Counter()
for (i, a), v in agg.items():
    if i < 100:
        total[i] += v[1]
print("outer calls by function (ticks):")
for k in sorted(total):
    print("  %-12s %12d" % (names[k], total[k]))
print()
for (i, a), v in sorted(agg.items(), key=lambda kv: (kv[0][1], kv[0][0])):
    nm = names[i % 100] + ("(nested)" if i >= 100 else "")
    print("%-20s calls %7d ticks %11d rows %9d  %s" % (nm, v[0], v[1], v[2], where[a]))
