# timed.py DIR RESULTS ROUND: the timed marks joined with the capture's intervals: where the generator's cycles,
# instructions and mispredicted branches are, by kind of interval, by statement class, by how common a statement's
# shape is and by whether its key was seen before.
import collections, sys
import steps
S = steps.load(sys.argv[1])
R = sys.argv[2]; rnd = sys.argv[3] if len(sys.argv) > 3 else '1'
I = steps.intervals(S)
N = S.names; K = S.K
def col(event):
    v = [float(l) for l in open('%s/marks-%s-%s.txt' % (R, event, rnd)) if not l.startswith('#')]
    assert len(v) == len(I), (len(v), len(I))
    return v
PLAIN = { 'cycles': float(sys.argv[4]) if len(sys.argv) > 4 else None, 'instructions': float(sys.argv[5]) if len(sys.argv) > 5 else None }
cols = {}
for e in ('cycles', 'instructions', 'misses'):
    v = col(e)
    tot = sum(v)
    over = 0.0
    if e != 'misses' and PLAIN[e] is not None:
        over = (tot - PLAIN[e]) / len(v)   # a mark's read, taken out of every interval so that the sum is the plain run's
    cols[e] = [x - over for x in v]
    print('%s: the marks\' sum %.3f M, a mark\'s read %.1f, after it %.3f M' % (e, tot / 1e6, over, sum(cols[e]) / 1e6))
CY, IN, MI = cols['cycles'], cols['instructions'], cols['misses']
TOT = (sum(CY), sum(IN), sum(MI))

def row(name, idx, tokens=None):
    c = sum(CY[i] for i in idx); n = sum(IN[i] for i in idx); m = sum(MI[i] for i in idx)
    t = tokens if tokens is not None else sum(I[i][2] - I[i][1] for i in idx)
    per = (' %6.1f cyc/tok %6.1f ins/tok %5.2f miss/tok' % (c / t, n / t, m / t)) if t else ''
    print('  %-34s %6d intervals %7d tokens  %6.2f M cycles (%4.1f%%) %6.2f M instr (%4.1f%%) %6.1f K misses (%4.1f%%)%s' %
          (name, len(idx), t, c / 1e6, 100 * c / TOT[0], n / 1e6, 100 * n / TOT[1], m / 1e3, 100 * m / TOT[2], per))

print('by kind of interval')
by = collections.defaultdict(list)
for i, x in enumerate(I): by[x[0]].append(i)
for k in steps.TAGS[:5]: row(k, by[k])

# file scope by what it declares
def fcls(i):
    kind, p0, p1 = I[i][:3]
    ks = [N[S.kinds[j]] for j in range(p0, p1)]
    if not ks: return '(none)'
    if i + 1 < len(I) and I[i + 1][0] == 'enter': return 'function definition head'
    if ks[0] == 'typedef': return 'typedef'
    if '{' in ks and ks[0] in ('struct', 'union', 'enum'): return 'record or enum definition'
    if '=' in ks: return 'object with initializer'
    if '(' in ks and ks[-1] == ';': return 'prototype'
    return 'other'
print('file scope')
f = collections.defaultdict(list)
for i in by['file']: f[fcls(i)].append(i)
for k in sorted(f, key=lambda k: -sum(CY[i] for i in f[k])): row(k, f[k])

# a step: its body interval with the end interval after it
def scls(p0, p1):
    k = N[S.kinds[p0]]
    if p1 - p0 == 1 and k in '{};': return k
    if k in ('if', 'while', 'do', 'for', 'switch', 'case', 'default', 'break', 'continue', 'return', 'goto'): return k
    if k == '<identifier>':
        if N[S.kinds[p0 + 1]] == ':': return 'label'
        if steps.binding(S, p0)[1] == steps.V_TYPEDEF: return 'declaration'
        return 'expression'
    if k == '(':
        if p1 - p0 == 9 and steps.shape(S, p0, p1) == '( ( void ) ( n ) ) ;': return 'assert'
        return 'expression'
    if S.K['void'] <= S.kinds[p0] <= S.K['_Alignas'] or k in ('_Static_assert', '__attribute__', '__extension__'): return 'declaration'
    return 'expression'
print('statement bodies by class (the body interval alone)')
b = collections.defaultdict(list)
for i in by['body']: b[scls(I[i][1], I[i][2])].append(i)
for k in sorted(b, key=lambda k: -sum(CY[i] for i in b[k])): row(k, b[k])

print('statement bodies by how common their shape is (kinds alone; shapes ranked by tokens)')
sh = collections.defaultdict(list)
for i in by['body']: sh[steps.key(S, I[i][1], I[i][2], 0)].append(i)
ranked = sorted(sh.values(), key=lambda g: -sum(I[i][2] - I[i][1] for i in g))
edges = [16, 64, 256, 1024, 4096, len(ranked)]
lo = 0
for hi in edges:
    idx = [i for g in ranked[lo:hi] for i in g]
    row('shapes %d to %d' % (lo + 1, hi), idx)
    m = sum(MI[i] for i in idx); print('      %.2f mispredictions a statement, %.1f tokens a statement, %.0f cycles a statement' % (m / len(idx), sum(I[i][2] - I[i][1] for i in idx) / len(idx), sum(CY[i] for i in idx) / len(idx)))
    lo = hi
print('statement bodies by how many their shape has (kinds alone)')
for lo, hi in ((1, 1), (2, 3), (4, 15), (16, 63), (64, 255), (256, 10**9)):
    idx = [i for g in sh.values() if lo <= len(g) <= hi for i in g]
    if idx:
        row('%d to %d instances' % (lo, hi) if hi < 10**9 else '%d or more' % lo, idx)
        print('      %.2f mispredictions a statement' % (sum(MI[i] for i in idx) / len(idx)))

for level in (0, 1, 2):
    print('statement bodies by novelty, key level %d' % level)
    seen = set(); first = []; rep = []
    for i in by['body']:
        k = steps.key(S, I[i][1], I[i][2], level)
        if k in seen: rep.append(i)
        else: seen.add(k); first.append(i)
    row('a key\'s first instance', first); row('repeats', rep)
