# Group a perf page-fault script's data addresses by the executable's sections (readelf -SW), else by region.
import re, sys, collections
def sections(path):
    out = []
    for line in open(path):
        m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)', line)
        if m and int(m.group(2), 16):
            out.append((int(m.group(2), 16), int(m.group(2), 16) + int(m.group(3), 16), m.group(1)))
    return out
for arm in ("base", "head"):
    secs = sections(f"{sys.argv[1]}/sections-{arm}.txt")
    counts = collections.Counter()
    for line in open(f"{sys.argv[1]}/pf-{arm}.txt"):
        f = line.split()
        if not f:
            continue
        addr = int(f[0], 16)
        name = next((n for lo, hi, n in secs if lo <= addr < hi), None)
        if name is None:
            name = "stack" if addr >= 0x7ff000000000 else ("mmap/heap" if addr > 0x10000000 else "other")
        counts[name] += 1
    print(arm, sum(counts.values()), dict(sorted(counts.items(), key=lambda x: -x[1])))
