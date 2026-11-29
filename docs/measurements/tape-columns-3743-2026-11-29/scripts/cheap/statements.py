# statements.py GEN CAPS RESULTS OUT NAME...: for each order NAME, a line a statement of GEN/NAME.statements.txt (its
# body's index among the capture's bodies, its tokens, then the cycles, the instructions and the mispredictions of
# its own turn of the statement loop: the mean of RESULTS/NAME-EVENT-*.txt's processes, a mark's read taken out at
# 29.0 cycles and 24.5 instructions), written to OUT/NAME-statements.txt. What analyze.py sums.
import glob, struct, sys
GEN, CAPS, RR, OUT = sys.argv[1:5]
READ = {'cycles': 29.0, 'instructions': 24.5, 'misses': 0.0}
for name in sys.argv[5:]:
    raw = open('%s/cap-%s/marks.bin' % (CAPS, name), 'rb').read()
    at = {}
    for i in range(len(raw) // 32):
        m = struct.unpack_from('<IIiIIIHBBI', raw, i * 32)
        if m[7] == 2: at[m[0]] = i
    vals = {}; counts = {}
    for e in READ:
        files = sorted(glob.glob('%s/%s-%s-*.txt' % (RR, name, e)))
        cols = [[(lambda v: 0.0 if v > 1e15 else v)(float(l)) for l in open(f) if not l.startswith('#')] for f in files]
        vals[e] = [sum(c[i] for c in cols) / len(cols) - READ[e] for i in range(len(cols[0]))]
        counts[e] = len(files)
    with open('%s/%s-statements.txt' % (OUT, name), 'w') as f:
        f.write('# %s: body, tokens, cycles (%d processes), instructions (%d), mispredictions (%d)\n' % (name, counts['cycles'], counts['instructions'], counts['misses']))
        for l in open('%s/%s.statements.txt' % (GEN, name)):
            b, n, first = (int(v) for v in l.split())
            i = at[first]
            f.write('%d %d %.1f %.1f %.2f\n' % (b, n, vals['cycles'][i], vals['instructions'][i], vals['misses'][i]))
