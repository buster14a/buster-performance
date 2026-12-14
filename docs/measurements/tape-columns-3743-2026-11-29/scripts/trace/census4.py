# census4.py DIR RESULTS ROUND PLAIN_CYCLES: the generator's cycles by novelty at three grains, each statement body's
# cycles shared among its tokens evenly. Grains: the whole statement; the statement cut into its skeleton and its
# operand phrases (census3.py's cut); and, as the floor of any cut, single tokens with their words (a token is new
# where its word was never seen before).
import collections, sys
import steps
S = steps.load(sys.argv[1])
R = sys.argv[2]; rnd = sys.argv[3]
I = steps.intervals(S)
N = S.names; K = S.K
v = [float(l) for l in open('%s/marks-cycles-%s.txt' % (R, rnd)) if not l.startswith('#')]
over = (sum(v) - float(sys.argv[4])) / len(v)
CY = [x - over for x in v]
GEN = sum(CY)
bodies = [(n, x) for n, x in enumerate(I) if x[0] == 'body']
BC = sum(CY[n] for n, x in bodies)
PRIM = {K['<identifier>'], K['<int>'], K['<number>'], K['<string>']}
PREFIX = {K['*'], K['&'], K['!'], K['-'], K['~']}
LP, RP, LB, RB, DOT, ARROW = K['('], K[')'], K['['], K[']'], K['.'], K['->']
OPERANDISH = {K[')'], K[']'], K['<identifier>'], K['<int>'], K['<number>'], K['<string>']}
def phrases(p0, p1):
    out = []; i = p0; kinds = S.kinds
    while i < p1:
        k = kinds[i]
        if k in PRIM:
            a = i
            while a > p0 and kinds[a - 1] in PREFIX and (a - 1 == p0 or kinds[a - 2] not in OPERANDISH) and (not out or out[-1][1] <= a - 1): a -= 1
            b = i + 1
            if k == K['<identifier>'] and b < p1 and kinds[b] == LP: i += 1; continue
            if k == K['<identifier>'] and steps.binding(S, i)[1] in (steps.V_TYPEDEF, 0) and kinds[i - 1] not in (DOT, ARROW): i += 1; continue
            while b < p1:
                if kinds[b] in (DOT, ARROW) and b + 1 < p1 and kinds[b + 1] == K['<identifier>']: b += 2
                elif kinds[b] == LB and b + 2 < p1 and kinds[b + 1] == K['<int>'] and kinds[b + 2] == RB: b += 3
                else: break
            out.append((a, b)); i = b
        else: i += 1
    return out
def result_class(a, b):
    last = None
    for i in range(b - 1, a - 1, -1):
        if S.kinds[i] == K['<identifier>']: last = i; break
    if last is None: return 'const'
    ty = S.members[2 * last] if (S.kinds[last - 1] in (DOT, ARROW) and last - 1 >= a) else steps.binding(S, last)[0]
    for p in reversed([N[S.kinds[i]] for i in range(a, b) if S.kinds[i] in PREFIX and i < last]):
        if p == '*': ty = ty - 1 if ty & 7 else ty
        elif p == '&': return 9
    return steps.type_class(S, ty)
print('the generator: %.2f M cycles; the statement bodies %.2f M' % (GEN / 1e6, BC / 1e6))
for level in (0, 1, 2):
    seen_stmt = set(); seen_p = set(); seen_s = set(); seen_w = set()
    c_stmt = 0.0; c_ps = 0.0; c_tok = 0.0
    for n, (kind, p0, p1, c0, c1, snap, mi) in bodies:
        cyc = CY[n]; per = cyc / (p1 - p0)
        k = steps.key(S, p0, p1, level, c0 if level else None)
        if k not in seen_stmt: seen_stmt.add(k); c_stmt += cyc
        ph = phrases(p0, p1); skel = []; j = p0; fresh = 0
        for a, b in ph:
            for i in range(j, a): skel.append(steps.word(S, i, level, c0 if level else None))
            form = tuple(S.kinds[i] for i in range(a, b))
            skel.append(('ph', form if level == 0 else (form, result_class(a, b))))
            key = (form,) if level == 0 else steps.key(S, a, b, level, c0)
            if key not in seen_p: seen_p.add(key); fresh += b - a
            j = b
        for i in range(j, p1): skel.append(steps.word(S, i, level, c0 if level else None))
        skel = tuple(skel)
        if skel not in seen_s: seen_s.add(skel); fresh += (p1 - p0) - sum(b - a for a, b in ph)
        c_ps += per * fresh
        for i in range(p0, p1):
            w = steps.word(S, i, level, c0 if level else None)
            if w not in seen_w: seen_w.add(w); c_tok += per
    print('key level %d: cycles in what is new: whole statements %.2f M (%.1f%% of the generator); skeleton and phrases %.2f M (%.1f%%); single tokens %.2f M (%.1f%%)'
          % (level, c_stmt / 1e6, 100 * c_stmt / GEN, c_ps / 1e6, 100 * c_ps / GEN, c_tok / 1e6, 100 * c_tok / GEN))
