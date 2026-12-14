# stats.py: the G2 holds' medians and paired differences (instructions:u, cycles:u, task-clock), run from the
# record's directory: python3 scripts/stats.py
import sys, statistics as st
def load(p):
    d = {}
    for line in open(p):
        f = line.split()
        if len(f) < 4 or f[2] != 'status' or f[3] != '0':
            continue
        r, side = int(f[0]), f[1]
        vals = {}
        for tok in f[4:]:
            v, e = tok.split(',')
            vals[e] = float(v)
        d.setdefault(side, {})[r] = vals
    return d
def report(p, pairs):
    d = load(p)
    print(p)
    for side in d:
        ins = [d[side][r]['instructions:u'] for r in sorted(d[side])]
        cyc = [d[side][r]['cycles:u'] for r in sorted(d[side])]
        tc = [d[side][r]['task-clock'] for r in sorted(d[side])]
        print(f"  {side:7s} n={len(ins)} ins median {st.median(ins):,.0f} min {min(ins):,.0f} max {max(ins):,.0f}  cycles:u median {st.median(cyc):,.0f}  task-clock median {st.median(tc):.2f} ms")
    for a, b in pairs:
        rs = sorted(set(d[a]) & set(d[b]))
        di = [d[b][r]['instructions:u'] - d[a][r]['instructions:u'] for r in rs]
        dc = [(d[b][r]['cycles:u'] / d[a][r]['cycles:u'] - 1) * 100 for r in rs]
        dt = [(d[b][r]['task-clock'] / d[a][r]['task-clock'] - 1) * 100 for r in rs]
        print(f"  {a}->{b}: rounds {len(rs)} ins paired median {st.median(di):+,.0f} range {min(di):+,.0f}..{max(di):+,.0f}; cycles:u paired median {st.median(dc):+.2f}%; task-clock paired median {st.median(dt):+.2f}%")
report('g2-eval/rounds.txt', [('base','head'),('head','eval'),('base','eval')])
report('g2-cw/rounds.txt', [('base','eval'),('eval','cw'),('main','merged'),('base','cw')])
report('g2-final/rounds.txt', [('main','final'),('merged','final'),('main','merged')])
report('g2-shift/rounds.txt', [('merged', s) for s in ['final', 'shift16', 'shift64', 'shift144', 'shift224', 'shift304']])
report('g2-shift-2/rounds.txt', [('merged', s) for s in ['final', 'shift384', 'shift768']])
report('g2-parts/rounds.txt', [('merged', s) for s in ['testonly', 'cconly', 'final', 'rebuilt']])
