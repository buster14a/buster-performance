# marks.py CAPTURE RESULTS DUMP: the first pass by the marks' counters: every interval of the statement loop in the
# build with the emulation off, with statements set aside and nothing else (first), and with the whole emulation
# (sorted), by what the interval is. DUMP is col_main's --defer-dump (a line a set-aside statement: its first token).
# A mark's read is taken out at 29.0 cycles and 24.5 instructions.
import collections, glob, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'trace'))
import steps
S = steps.load(sys.argv[1]); RES = sys.argv[2]
I = steps.intervals(S)
aside = {int(l.split()[0]) for l in open(sys.argv[3])}
READ = {'cycles': 29.0, 'instructions': 24.5, 'misses': 0.0}
def load(name, event):
    files = sorted(glob.glob('%s/%s-%s-*.txt' % (RES, name, event)))
    cols = [[(lambda v: 0.0 if v > 1e15 else v)(float(l)) for l in open(f) if not l.startswith('#')] for f in files]
    assert all(len(c) == len(I) for c in cols), (name, event, [len(c) for c in cols], len(I))
    return [sum(c[i] for c in cols) / len(cols) - READ[event] for i in range(len(I))], len(files)
N = S.names
def cls(i, x):
    kind = x[0]
    if kind == 'body':
        first = N[S.kinds[x[1]]]
        if x[1] in aside: return 'set aside: if head' if first == 'if' else 'set aside: expression statement'
        if first == 'if': return 'in place: if head'
        if first in ('{', '}'): return 'in place: ' + first
        if first in ('return', 'for', 'while', 'do', 'switch', 'case', 'default', 'break', 'continue', 'goto', 'else', ';'): return 'in place: ' + ('return' if first == 'return' else 'other control')
        if S.kinds[x[1]] >= S.K['void'] and first not in ('sizeof',): return 'in place: declaration'
        if S.kinds[x[1]] == S.IDENT and steps.binding(S, x[1])[1] == steps.V_TYPEDEF: return 'in place: declaration'
        if S.kinds[x[1]] == S.IDENT and N[S.kinds[x[1] + 1]] == ':': return 'in place: label'
        return 'in place: expression statement'
    if kind == 'end':
        # the statement's end: by the statement before it
        p = I[i - 1]
        return 'end after a set-aside statement' if p[0] == 'body' and p[1] in aside else 'end after another'
    return kind
groups = collections.OrderedDict()
for i, x in enumerate(I): groups.setdefault(cls(i, x), []).append(i)
names = [n for n in ('off', 'first', 'sorted') if glob.glob('%s/%s-cycles-*.txt' % (RES, n))]
data = {}
for n in names:
    for e in ('cycles', 'instructions', 'misses'):
        data[n, e], count = load(n, e)
        print('%s %s: %d processes, total %.3f M' % (n, e, count, sum(data[n, e]) / 1e6))
print()
print('%-34s %7s | %s' % ('interval', 'count', ' | '.join('%-34s' % (n + ': M cycles, M instr, K misses') for n in names)))
order = sorted(groups, key=lambda g: -sum(data[names[0], 'cycles'][i] for i in groups[g]))
for g in order:
    idx = groups[g]
    print('%-34s %7d | %s' % (g, len(idx), ' | '.join('%10.3f %10.3f %10.1f  ' % (sum(data[n, 'cycles'][i] for i in idx) / 1e6, sum(data[n, 'instructions'][i] for i in idx) / 1e6, sum(data[n, 'misses'][i] for i in idx) / 1e3) for n in names)))
print()
for g in ('set aside: expression statement', 'set aside: if head', 'end after a set-aside statement'):
    idx = groups.get(g, [])
    if idx:
        print('%-34s a statement: %s' % (g, ' | '.join('%s %.1f cycles %.1f instr %.2f misses' % (n, sum(data[n, 'cycles'][i] for i in idx) / len(idx), sum(data[n, 'instructions'][i] for i in idx) / len(idx), sum(data[n, 'misses'][i] for i in idx) / len(idx)) for n in names)))
