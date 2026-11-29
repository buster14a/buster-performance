# census2.py DIR: what the statement bodies are by their first token, and what file scope holds.
import collections, sys
import steps
S = steps.load(sys.argv[1])
I = steps.intervals(S)
N = S.names
bodies = [x for x in I if x[0] == 'body']
BT = sum(x[2] - x[1] for x in bodies)
# statement classes by the switch's case
def cls(p0, p1):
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
    if S.K['void'] <= S.kinds[p0] <= S.K['_Alignas'] or k == '_Static_assert' or k in ('__attribute__', '__extension__'): return 'declaration'
    return 'expression'
c_n = collections.Counter(); c_t = collections.Counter(); c_c = collections.Counter()
for kind, p0, p1, c0, c1, snap, mi in bodies:
    c = cls(p0, p1); c_n[c] += 1; c_t[c] += p1 - p0; c_c[c] += c1 - c0
print('statement bodies by class: count, tokens, share of body tokens, code bytes')
for c, t in c_t.most_common(): print('  %-12s %6d %7d %5.1f%% %7d' % (c, c_n[c], t, 100.0 * t / BT, c_c[c]))
# file scope: each interval's tokens by what it declares
files = [x for x in I if x[0] == 'file']
FT = sum(x[2] - x[1] for x in files)
f_n = collections.Counter(); f_t = collections.Counter()
def fcls(p0, p1, nxt):
    ks = [N[S.kinds[i]] for i in range(p0, p1)]
    if not ks: return "(none)"
    if nxt == 'enter': return 'function definition head'
    if ks[0] == 'typedef': return 'typedef' + (' with a record or enum body' if '{' in ks else '')
    if '{' in ks and ks[0] in ('struct', 'union', 'enum') : return 'record or enum definition'
    if '=' in ks: return 'object with initializer'
    if '(' in ks and ks[-1] == ';' : return 'prototype or function pointer object'
    if p1 - p0 == 1: return ';'
    return 'object or tag declaration'
for n, (kind, p0, p1, c0, c1, snap, mi) in enumerate(I):
    if kind != 'file': continue
    c = fcls(p0, p1, I[n + 1][0] if n + 1 < len(I) else '')
    f_n[c] += 1; f_t[c] += p1 - p0
print('file scope: %d tokens in %d declarations' % (FT, len(files)))
for c, t in f_t.most_common(): print('  %-40s %6d %7d %5.1f%%' % (c, f_n[c], t, 100.0 * t / FT))
