# Medians over runs of the counters each re-lowering pass read inside itself (one pass a process).
import sys, glob, statistics, re, os
root = sys.argv[1]
names = [('o', 'source order'), ('h', 'shuffled'), ('s', 'sorted by kinds'), ('c', 'sorted by kinds, then binding classes'), ('l', 'sorted by length, then kinds')]
for corpus in sorted(os.listdir(root)):
    d = os.path.join(root, corpus)
    if not os.path.isdir(d): continue
    rows = {}; rec = None; bad = 0; unreliable = 0
    for ps, _ in names:
        vals = []
        for f in sorted(glob.glob(os.path.join(d, 'census_%s_*.txt' % ps))):
            t = open(f).read()
            m = re.search(r'counters, .*?cycles ([\d.]+)M\s+instructions ([\d.]+)M\s+branches ([\d.]+)M\s+mispredicts ([\d.]+)K\s+\((.*?)\)', t)
            if m:
                vals.append(tuple(float(m.group(i)) for i in range(1, 5)))
                if 'never multiplexed' not in m.group(5): unreliable += 1
            r = re.search(r'recorded \(changed only micro-ops and labels\): (\d+) units, (\d+) tokens, ([\d.]+)M ticks in the compile itself \(([\d.]+)% of unit ticks\)', t)
            if r: rec = r
            b = re.search(r'units that did not replay cleanly: (\d+)', t)
            if b: bad = max(bad, int(b.group(1)))
        rows[ps] = (tuple(statistics.median(v[i] for v in vals) for i in range(4)), len(vals), (min(v[0] for v in vals), max(v[0] for v in vals)))
    print("== %s: %s units recorded (%s tokens, %s%% of unit ticks); %d runs a pass; unreliable counter reads %d; units that did not replay cleanly %d" % (corpus, rec.group(1), rec.group(2), rec.group(4), rows['o'][1], unreliable, bad))
    print("%-40s %9s %15s %9s %9s %9s %10s %10s" % ('pass', 'cycles_M', 'range', 'insns_M', 'bmiss_K', 'IPC', 'cyc/source', 'miss/source'))
    src = rows['o'][0]
    for ps, nm in names:
        (c, i, b, m), n, (lo, hi) = rows[ps]
        print("%-40s %9.3f %7.3f-%7.3f %9.3f %9.1f %9.2f %10.3f %10.3f" % (nm, c, lo, hi, i, m, i / c, c / src[0], m / src[3]))
    s = rows['s'][0]
    print("   a mispredict avoided by sorting saved %.1f cycles" % ((src[0] - s[0]) * 1e6 / ((src[3] - s[3]) * 1e3)))
