# funcsum.py BASE.hist BASE.bin HEAD.hist HEAD.bin: each function's executed instructions in the two stepped runs
# (stephist's OFFSET COUNT lines, offsets from the executable's mapping at 0x200000), and their differences.
import bisect, subprocess, sys
def load(hist, binary):
    syms = []
    for line in subprocess.run(['nm', '-n', binary], capture_output=True, text=True).stdout.splitlines():
        f = line.split()
        if len(f) == 3 and f[1] in 'tTwW':
            syms.append((int(f[0], 16), f[2]))
    addrs = [a for a, _ in syms]
    totals = {}
    total = 0
    for line in open(hist):
        if line.startswith('#'):
            continue
        f = line.split()
        a = int(f[0], 16) + 0x200000
        c = int(f[1])
        i = bisect.bisect_right(addrs, a) - 1
        name = syms[i][1] if i >= 0 else '?'
        totals[name] = totals.get(name, 0) + c
        total += c
    return totals, total
b, bt = load(sys.argv[1], sys.argv[2])
h, ht = load(sys.argv[3], sys.argv[4])
print('total', bt, ht, ht - bt, '%+.3f%%' % (100.0 * (ht - bt) / bt))
rows = sorted(((h.get(k, 0) - b.get(k, 0), k) for k in set(b) | set(h)), key=lambda r: -abs(r[0]))
for d, k in rows[:40]:
    if d != 0:
        print('%+9d %10d %10d %s' % (d, b.get(k, 0), h.get(k, 0), k))
