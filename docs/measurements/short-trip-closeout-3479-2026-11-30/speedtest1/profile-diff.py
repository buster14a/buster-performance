# profile-diff.py VEC.txt NOVEC.txt: speedtest1's instruction samples (one per 20,011 user instructions) by symbol, the
# symbols whose samples differ most between the vectorized and the scalar build, in millions of instructions.
import sys, re
def load(path):
    d = {}
    for line in open(path):
        m = re.match(r'\s*[\d.]+%\s+(\d+)\s+\[\.\]\s+(\S+)', line)
        if m: d[m.group(2)] = d.get(m.group(2), 0) + int(m.group(1))
    return d
v, s = load(sys.argv[1]), load(sys.argv[2])
period = 20011
print(f'total: vec {sum(v.values())*period/1e6:.1f} M, novec {sum(s.values())*period/1e6:.1f} M')
diff = sorted(((v.get(k, 0) - s.get(k, 0)) * period / 1e6, k) for k in set(v) | set(s))
for d, k in diff[:6] + diff[-10:]:
    if abs(d) >= 0.1: print(f'  {d:+8.2f} M  {k}  (vec {v.get(k,0)*period/1e6:.2f} M, novec {s.get(k,0)*period/1e6:.2f} M)')
