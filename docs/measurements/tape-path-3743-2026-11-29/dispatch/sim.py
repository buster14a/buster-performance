# Online last-value prediction with k tokens of history (longest matching context wins, as a TAGE-like predictor
# would): mispredicted fraction of a per-token dispatch over sqlite3.c's stream, for several ways of merging kinds
# into dispatch targets.
import pickle, sys
toks = pickle.load(open('/home/user/work/toks.pkl','rb'))
def simulate(seq, maxk=8):
    tables = [dict() for _ in range(maxk + 1)]
    miss = 0
    n = len(seq)
    hist = ()
    for i, s in enumerate(seq):
        pred = None
        for k in range(min(maxk, len(hist)), -1, -1):
            ctx = hist[len(hist)-k:] if k else ()
            p = tables[k].get(ctx)
            if p is not None:
                pred = p; break
        if pred != s: miss += 1
        for k in range(0, min(maxk, len(hist)) + 1):
            ctx = hist[len(hist)-k:] if k else ()
            tables[k][ctx] = s
        hist = (hist + (s,))[-maxk:]
    return miss / n
raw = []
ids = {}
for k, t in toks:
    key = t if k in ('punct','kw') else k
    raw.append(ids.setdefault(key, len(ids)))
cls = list(open('classes.bin','rb').read())
# coarse: what an expression engine with table-driven operators would branch on
binary_only = {3}; amb = {4}; assign = {5}
def coarse(c):
    if c in (0, 1, 2): return 'operand'
    if c in (3, 4, 5): return 'operator'   # binary, ambiguous, assignment: one data-driven path
    if c in (7, 9, 12, 13): return {7:')', 9:']', 12:';', 13:','}[c]
    return c
co = [coarse(c) for c in cls]
co2 = ['T' if x in (')', ']', ';', ',') else x for x in co]   # terminators merged too
for name, seq in (('raw kinds (89)', raw), ('classes (35)', cls), ('operands and operators merged', co), ('terminators merged too', co2)):
    print(f"{name:34s} distinct {len(set(seq)):3d}  miss/token: k=2 {simulate(seq,2):.3f}  k=4 {simulate(seq,4):.3f}  k=8 {simulate(seq,8):.3f}  k=16 {simulate(seq,16):.3f}")
