#!/usr/bin/env python3
# gate_table.py DIR BASE VARIANT...: per kind and size bin, each variant's ticks against the base's, by round and the
# median of the rounds' ratios; and the benchmarks' verify lines.
import glob, os, re, statistics, struct, sys
d, base, variants = sys.argv[1], sys.argv[2], sys.argv[3:]
kinds = ['parameters first, at most 16', 'parameters first, more than 16', 'parameters not first']
bins = ['<16', '<32', '<64', '<128', '<512', '512+']
def read(path):
    values = struct.unpack('<54Q', open(path, 'rb').read()[:432])
    return [[values[(k * 6 + b) * 3:(k * 6 + b) * 3 + 3] for b in range(6)] for k in range(3)]
rounds = sorted({int(re.search(r'-(\d+)\.bin$', p).group(1)) for p in glob.glob(d + '/ticks-*.bin')})
inputs = sorted({re.search(r'ticks-[^-]+-(.+)-\d+\.bin$', os.path.basename(p)).group(1) for p in glob.glob(d + '/ticks-*.bin')})
def total(v, r, which):
    t = [[[0, 0, 0] for b in range(6)] for k in range(3)]
    for i in which:
        x = read('%s/ticks-%s-%s-%d.bin' % (d, v, i, r))
        for k in range(3):
            for b in range(6):
                for j in range(3):
                    t[k][b][j] += x[k][b][j]
    return t
for which, title in [(inputs, 'all inputs')] + [([i], i) for i in inputs]:
    print('##', title)
    b0 = total(base, rounds[0], which)
    print('| kind | bin | calls | rows | base ticks/row (median) | ' + ' | '.join('%s / base, by round | median' % v for v in variants) + ' |')
    print('|---|---|---|---|---|' + '---|---|' * len(variants))
    for k in list(range(3)) + [3]:
        for b in list(range(6)) + [6]:
            def get(t):
                ks = range(3) if k == 3 else [k]
                bs = range(6) if b == 6 else [b]
                return [sum(t[kk][bb][j] for kk in ks for bb in bs) for j in range(3)]
            calls, rows, _ = get(b0)
            if calls == 0:
                continue
            bt = {r: get(total(base, r, which))[2] for r in rounds}
            line = '| %s | %s | %d | %d | %.2f |' % ('all' if k == 3 else kinds[k], 'all' if b == 6 else bins[b], calls, rows, statistics.median(bt.values()) / max(rows, 1))
            for v in variants:
                ratios = [get(total(v, r, which))[2] / bt[r] for r in rounds]
                line += ' %s | **%.3f** |' % (', '.join('%.3f' % x for x in ratios), statistics.median(ratios))
            print(line)
    print()
for name in []:
    print('##', name)
    for v in [base] + variants:
        for r in rounds:
            p = '%s/%s-%s-%d.txt' % (d, name, v, r)
            if os.path.exists(p):
                for l in open(p):
                    if re.match(r'\s*verify|.*instructions.*verify|^\s*\d+ ', l) and 'benchmark-ir-source:' not in l:
                        print(v, r, l.rstrip())
