import sys, subprocess, collections
binary, path = sys.argv[1], sys.argv[2]
names = {1: "shape", 2: "rows", 3: "cfg_validated", 4: "dominance", 5: "joins", 6: "dominators_analyze", 7: "validate_reachable", 8: "liveness_validate_plan"}
rows = [line.split() for line in open(path)]
addresses = sorted({r[1] for r in rows})
out = subprocess.run(["addr2line", "-i", "-f", "-C", "-e", binary] + ["0x%x" % (int(a, 16) - 1) for a in addresses], capture_output=True, text=True).stdout.split("\n")
# addr2line -i prints a variable number of lines per address; separate with a sentinel run per address instead
where = {}
for a in addresses:
    o = subprocess.run(["addr2line", "-i", "-f", "-e", binary, "0x%x" % (int(a, 16) - 1)], capture_output=True, text=True).stdout.strip().split("\n")
    chain = []
    for k in range(0, len(o) - 1, 2):
        chain.append("%s@%s" % (o[k], o[k + 1].split("/")[-1].split(" ")[0]))
    where[a] = " < ".join(chain[:5])
total = collections.Counter()
for r in rows:
    total[int(r[0])] += int(r[3])
grand = sum(v for k, v in total.items() if k in (2, 3, 4, 5, 7, 8) or k == 1)
print("by function (ticks, nested counted in each):")
for k in sorted(total):
    print("  %-24s %12d" % (names[k], total[k]))
print()
for r in sorted(rows, key=lambda r: (int(r[0]), -int(r[3]))):
    print("%-22s calls %6s ticks %11s size %9s  %s" % (names[int(r[0])], r[2], r[3], r[4], where[r[1]]))
