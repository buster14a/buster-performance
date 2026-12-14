# unused.py DIR RESULTS ROUND PLAIN_CYCLES: what the generator spends on what the object does not need: file-scope
# declarations whose name no later token mentions, and static functions no kept function or initializer mentions
# (reachability from the functions with external linkage and from file-scope initializers, a mention counting as a
# use).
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
# every identifier's token positions
uses = collections.defaultdict(list)
for i, k in enumerate(S.kinds):
    if k == S.IDENT: uses[S.data[i]].append(i)
import bisect
# functions: enter interval -> (first body mark .. exit), the symbol at its start
sym_at = {}
for si, s in enumerate(S.syms):
    if s[6] == 1 and (s[7] & 0x80) == 0: sym_at[s[0]] = si
funcs = []   # (sym, head interval index, first interval index, last interval index, token range)
n = 0
while n < len(I):
    if I[n][0] == 'enter':
        start = (I[n][3] + 15) & ~15
        m = n
        while I[m][0] != 'exit': m += 1
        funcs.append((sym_at.get(start), n - 1, n, m, I[n - 1][1], I[m][2]))
        n = m
    n += 1
print('%d function definitions' % len(funcs))
fn_of_sym = {f[0]: f for f in funcs if f[0] is not None}
def mentions(p0, p1):
    out = set()
    for i in range(p0, p1):
        if S.kinds[i] == S.IDENT and S.kinds[i - 1] not in (S.DOT, S.ARROW):
            b = steps.binding(S, i)
            if b[1] in (steps.V_GLOBAL, steps.V_ADDR_GLOBAL, steps.V_GOT) and b[6] in fn_of_sym: out.add(b[6])
    return out
STATIC = 0x04
roots = set()
for f in funcs:
    if f[0] is not None and not (S.syms[f[0]][7] & STATIC): roots.add(f[0])
in_fn = [False] * len(I)
for f in funcs:
    for k in range(f[1], f[3] + 1): in_fn[k] = True
for n, x in enumerate(I):
    if x[0] == 'file' and not in_fn[n]: roots |= mentions(x[1], x[2])
edges = {f[0]: mentions(f[4], f[5]) - {f[0]} for f in funcs if f[0] is not None}
reach = set(roots); work = list(roots)
while work:
    s = work.pop()
    for t in edges.get(s, ()):
        if t not in reach: reach.add(t); work.append(t)
dead = [f for f in funcs if f[0] is not None and f[0] not in reach]
dt = sum(f[5] - f[4] for f in dead); dc = sum(CY[k] for f in dead for k in range(f[1], f[3] + 1))
print('static functions nothing kept mentions: %d of %d, %d tokens, %.2f M cycles (%.1f%% of the generator), %d bytes of code'
      % (len(dead), len(funcs), dt, dc / 1e6, 100 * dc / GEN, sum(I[f[3]][4] - I[f[2]][3] for f in dead)))
print('   ', ', '.join(S.idents[S.syms[f[0]][2]] for f in dead[:30]))
# prototypes and other file-scope declarations whose declared names are never mentioned later
def declared(p0, p1):
    # the names the declaration binds: identifiers whose binding at its end is a global/typedef and that are not after . or ->; rough: the last identifier before the first ( at depth 0, or before ; or =
    ks = S.kinds
    depth = 0; last = None
    for i in range(p0, p1):
        k = N[ks[i]]
        if k == '(':
            if depth == 0 and last is not None and N[ks[i - 1]] == '<identifier>': return last
            depth += 1
        elif k == ')': depth -= 1
        elif k == '<identifier>' and depth == 0: last = i
        elif k in ('=', '{') and depth == 0: break
    return last
unused_t = 0; unused_c = 0.0; unused_n = 0; proto_t = 0; proto_n = 0
for n, x in enumerate(I):
    if x[0] != 'file' or in_fn[n] or x[2] == x[1]: continue
    ks = [N[S.kinds[i]] for i in range(x[1], x[2])]
    if ks[0] == 'typedef' or '{' in ks or '=' in ks or '(' not in ks or ks[-1] != ';': continue
    proto_n += 1; proto_t += x[2] - x[1]
    d = declared(x[1], x[2])
    if d is None: continue
    ident = S.data[d]
    u = uses[ident]
    later = bisect.bisect_right(u, x[2] - 1)
    # mentioned later, outside other prototypes of the same name?
    used = False
    for i in u[later:]:
        used = True; break
    if not used: unused_n += 1; unused_t += x[2] - x[1]; unused_c += CY[n]
print('prototypes: %d, %d tokens; never mentioned after their declaration: %d, %d tokens, %.2f M cycles (%.1f%% of the generator)' % (proto_n, proto_t, unused_n, unused_t, unused_c / 1e6, 100 * unused_c / GEN))
