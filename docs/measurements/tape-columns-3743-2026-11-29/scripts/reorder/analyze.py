# analyze.py CAPTURE RESULTS TEMPLATES GEN CAPS REORDER_RESULTS: sqlite3.c's expression statements and `if` heads
# compiled by the unchanged generator in four orders (reorder.py's units): cycles, instructions and mispredictions
# of the statements' own turns of the statement loop, by order; for all of them, for those whose key is seen once
# in the unit and for the others; beside what the same statements cost where they stand in sqlite3.c. A mark's read
# is taken out at 29.0 cycles and 24.5 instructions.
import collections, glob, os, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'trace'))
import steps
CAP, RES, TPL, GEN, CAPS, RR = sys.argv[1:7]
ROUND = sys.argv[7] if len(sys.argv) > 7 else '1'
READ = {'cycles': 29.0, 'instructions': 24.5, 'misses': 0.0}
EVENTS = ('cycles', 'instructions', 'misses')
tpl = [int(l.split()[5]) for l in open(TPL + '/bodies.txt')]
# the statements where they stand: the first capture's body intervals and the first round's marks
S = steps.load(CAP)
I = steps.intervals(S)
body_at = [i for i, x in enumerate(I) if x[0] == 'body']
orig = {}
for e in EVENTS:
    v = [float(l) for l in open('%s/marks-%s-%s.txt' % (RES, e, ROUND)) if not l.startswith('#')]
    orig[e] = [x - READ[e] for x in v]
def marks_of(path):
    raw = open(path, 'rb').read()
    return [struct.unpack_from('<IIiIIIHBBI', raw, i * 32) for i in range(len(raw) // 32)]
def report(title, rows):
    # rows: (tokens, cycles, instr, misses) a statement
    n = len(rows); t = sum(r[0] for r in rows); c = sum(r[1] for r in rows); ins = sum(r[2] for r in rows); m = sum(r[3] for r in rows)
    print('  %-34s %6d statements %7d tokens  %7.3f M cycles  %7.3f M instr  %7.1f K misses | a statement %6.1f cycles %5.2f misses | a token %5.1f cycles %5.3f misses'
          % (title, n, t, c / 1e6, ins / 1e6, m / 1e3, c / n, m / n, c / t, m / t))
    return c, m
kept = [int(l) for l in open(GEN + '/kept.txt')]
print('where they stand in sqlite3.c (%s)' % ('one compile a process, the mean of 15 processes' if ROUND == 'fresh' else '31 compiles in a process'))
rows = [(I[body_at[b]][2] - I[body_at[b]][1], orig['cycles'][body_at[b]], orig['instructions'][body_at[b]], orig['misses'][body_at[b]]) for b in kept]
report('all', rows)
report('key seen once', [r for r, b in zip(rows, kept) if tpl[b] == 0])
report('key seen twice or more', [r for r, b in zip(rows, kept) if tpl[b] != 0])
is_if = {b: S.names[S.kinds[I[body_at[b]][1]]] == 'if' for b in kept}
report('expression statements', [r for r, b in zip(rows, kept) if not is_if[b]])
report('if heads', [r for r, b in zip(rows, kept) if is_if[b]])
base = None
ORDERS = sys.argv[8].split(',') if len(sys.argv) > 8 else ['source', 'shuffled', 'windowed', 'sorted']
for name in ORDERS:
    M = marks_of('%s/cap-%s/marks.bin' % (CAPS, name))
    at = {}
    for i, m in enumerate(M):
        if m[7] == 2: at[m[0]] = i     # a statement loop's turn, by its first token
    st = [tuple(int(v) for v in l.split()) for l in open('%s/%s.statements.txt' % (GEN, name))]
    vals = {}
    counts = {}
    for e in EVENTS:
        files = sorted(glob.glob('%s/%s-%s-*.txt' % (RR, name, e)))
        cols = [[(lambda v: 0.0 if v > 1e15 else v)(float(l)) for l in open(f) if not l.startswith("#")] for f in files]   # (a count that stepped back a little across a switch reads as 2^64)
        vals[e] = [sum(c[i] for c in cols) / len(cols) - READ[e] for i in range(len(cols[0]))]
        counts[e] = len(files)
    rows = []
    for b, ntok, first in st:
        i = at[first]
        rows.append((ntok, vals['cycles'][i], vals['instructions'][i], vals['misses'][i]))
    print('%s order (one compile a process; the mean of %d processes for cycles, %d for mispredictions, %d for instructions)' % (name, counts['cycles'], counts['misses'], counts['instructions']))
    c, m = report('all', rows)
    report('key seen once', [r for r, (b, n, f) in zip(rows, st) if tpl[b] == 0])
    report('key seen twice or more', [r for r, (b, n, f) in zip(rows, st) if tpl[b] != 0])
    report('expression statements', [r for r, (b, n, f) in zip(rows, st) if not is_if[b]])
    report('if heads', [r for r, (b, n, f) in zip(rows, st) if is_if[b]])
    if base is None: base = (c, m)
    else: print('  against source order: %.2f of the cycles, %.2f of the mispredictions; a misprediction less is %.1f cycles less' % (c / base[0], m / base[1], (base[0] - c) / (base[1] - m) if base[1] != m else 0.0))
