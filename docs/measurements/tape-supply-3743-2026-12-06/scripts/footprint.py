#!/usr/bin/env python3
# footprint.py LINK SCRIPT.xz...: the code a compile runs, from samples' addresses: how many 64-byte lines hold given
# shares of the samples, in all and by the part of the tape path; and the size of the functions the samples fall in.
import lzma, subprocess, sys, bisect, collections
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from parts import part
syms = []
for l in subprocess.run(['nm', '-S', sys.argv[1]], capture_output=True, text=True).stdout.splitlines():
    a = l.split()
    if len(a) == 4 and a[2] in 'tTwW': syms.append((int(a[0], 16), int(a[1], 16), a[3]))
syms.sort()
starts = [s[0] for s in syms]
def find(ip):
    i = bisect.bisect_right(starts, ip) - 1
    if i >= 0 and ip < syms[i][0] + max(syms[i][1], 1): return syms[i]
    return None
for path in sys.argv[2:]:
    lines = collections.Counter(); byp = {}; funcs = collections.Counter(); n = 0; out = 0
    for l in lzma.open(path, 'rt'):
        a = l.split()
        ip = int(a[2], 16) if len(a) >= 3 else int(a[0], 16)
        s = find(ip)
        if s is None: out += 1; continue
        n += 1; lines[ip >> 6] += 1; funcs[s] += 1
        byp.setdefault(part(s[2]), collections.Counter())[ip >> 6] += 1
    print(path.split('/')[-1], 'samples in the executable:', n, 'outside:', out)
    def cover(c, label):
        t = sum(c.values()); acc = 0; res = []; marks = [0.5, 0.8, 0.9, 0.95, 0.99, 1.0]; m = 0
        for i, (k, v) in enumerate(c.most_common()):
            acc += v
            while m < len(marks) and acc >= marks[m] * t - 1e-9:
                res.append(i + 1); m += 1
        print('  %-46s %7d samples; lines for 50/80/90/95/99/100%%: %s  (KB for 90%%: %.1f, 99%%: %.1f)' % (label, t, ' '.join('%5d' % r for r in res), res[2] * 64 / 1024, res[4] * 64 / 1024))
    cover(lines, 'all')
    for p, c in sorted(byp.items(), key=lambda kv: -sum(kv[1].values())): cover(c, p)
    gen = collections.Counter(); front = collections.Counter()
    for p, c in byp.items():
        (gen if p.startswith('generator') else front if p.startswith('front') else collections.Counter()).update(c)
    cover(gen, 'the generator'); cover(front, 'the front')
    hot = sorted(funcs.items(), key=lambda kv: -kv[1])
    t = sum(funcs.values()); acc = 0; size = 0
    for i, (s, v) in enumerate(hot):
        acc += v; size += s[1]
        if acc >= 0.9 * t: print('  functions holding 90%% of the samples: %d, %.1f KB of text' % (i + 1, size / 1024)); break
