# features.py DIR RESULTS ROUND PLAIN_CYCLES PLAIN_INSTRUCTIONS: what a statement's cost is made of. Every statement
# body with code-making tokens as a row of counts (its names, constants, members, calls and their arguments, binary
# operators, assignments, ...), the timed marks' cycles, instructions and mispredictions as what the counts explain:
# a least-squares fit a counter. Then the same fit for the bodies whose key is seen once and for the others, and the
# share of the bodies' cycles each kind of token carries.
import collections, sys
import numpy as np
import steps
S = steps.load(sys.argv[1])
R = sys.argv[2]; rnd = sys.argv[3]
I = steps.intervals(S)
N = S.names; K = S.K
def col(event, plain):
    v = [float(l) for l in open('%s/marks-%s-%s.txt' % (R, event, rnd)) if not l.startswith('#')]
    over = (sum(v) - plain) / len(v) if plain else 0.0
    return [x - over for x in v]
CY = col('cycles', float(sys.argv[4])); IN = col('instructions', float(sys.argv[5])); MI = col('misses', 0)
BIN = {K[x] for x in ['*', '/', '%', '+', '-', '<<', '>>', '&', '^', '|', '<', '>', '<=', '>=', '==', '!=']}
LOGIC = {K['&&'], K['||']}
ASSIGN = {K[x] for x in ['=', '*=', '/=', '%=', '+=', '-=', '<<=', '>>=', '&=', '^=', '|=']}
OPERAND_END = {K[')'], K[']'], K['<identifier>'], K['<int>'], K['<number>'], K['<string>']}
names = ['a statement', 'name (local)', 'name (global or function)', 'name (enum constant)', 'name (other)', 'constant', 'string', 'member', 'call', 'argument', 'binary operator',
         'unary operator', '&& or ||', 'assignment', '? :', 'subscript', 'cast or parenthesis', '++ or --', 'keyword', 'other token']
def row(p0, p1):
    r = [0] * len(names); r[0] = 1
    kinds = S.kinds
    depth_call = []
    for i in range(p0, p1):
        k = kinds[i]; n = N[k]
        prev = kinds[i - 1] if i > p0 else 0
        if k == S.IDENT:
            if prev in (S.DOT, S.ARROW): r[7] += 1
            else:
                b = steps.binding(S, i)[1]
                if b in (steps.V_LOCAL, steps.V_ADDR_LOCAL): r[1] += 1
                elif b in (steps.V_GLOBAL, steps.V_ADDR_GLOBAL, steps.V_GOT, steps.V_BUILTIN): r[2] += 1
                elif b == steps.V_IMM: r[3] += 1
                else: r[4] += 1
        elif k in (S.INT, S.NUMBER): r[5] += 1
        elif k == S.STRING: r[6] += 1
        elif n == '(':
            if prev in OPERAND_END and prev != K[')'] or prev == K[')'] and False:
                r[8] += 1; depth_call.append(True)
                if kinds[i + 1] != K[')']: r[9] += 1
            else:
                r[16] += 1; depth_call.append(False)
        elif n == ')':
            if depth_call: depth_call.pop()
        elif n == ',':
            if depth_call and depth_call[-1]: r[9] += 1
            else: r[19] += 1
        elif k in LOGIC: r[12] += 1
        elif k in ASSIGN: r[13] += 1
        elif n == '?': r[14] += 1
        elif n == '[': r[15] += 1
        elif n in ('++', '--'): r[17] += 1
        elif k in BIN or n in ('!', '~'):
            if prev in OPERAND_END: r[10] += 1
            else: r[11] += 1
        elif k >= K['void']: r[18] += 1
        elif n in ('.', '->', ']', ':', ';'): pass
        else: r[19] += 1
    return r
def cls(p0, p1):
    k = N[S.kinds[p0]]
    if p1 - p0 == 1 and k in '{};': return None
    if p1 - p0 == 9 and steps.shape(S, p0, p1) == '( ( void ) ( n ) ) ;': return None
    if k in ('case', 'default', 'do', 'break', 'continue', 'goto'): return None
    if k == '<identifier>' and N[S.kinds[p0 + 1]] == ':': return None
    if k == '<identifier>' and steps.binding(S, p0)[1] == steps.V_TYPEDEF: return 'declaration'
    if S.K['void'] <= S.kinds[p0] <= S.K['_Alignas']: return 'declaration'
    return 'code'
rows = []; y = []; once = []
seen = collections.Counter()
keys = {}
for n, x in enumerate(I):
    if x[0] != 'body' or cls(x[1], x[2]) != 'code': continue
    keys[n] = steps.key(S, x[1], x[2], 1, x[3]); seen[keys[n]] += 1
for n, x in enumerate(I):
    if n not in keys: continue
    rows.append(row(x[1], x[2])); y.append((CY[n], IN[n], MI[n])); once.append(seen[keys[n]] == 1)
A = np.array(rows, dtype=float); Y = np.array(y); once = np.array(once)
print('%d statements with code (expressions, conditions, returns, loops\' heads), %d tokens; %.2f M cycles, %.2f M instructions, %.1f K mispredictions' %
      (len(rows), int(sum(x[2] - x[1] for n, x in enumerate(I) if n in keys)), Y[:, 0].sum() / 1e6, Y[:, 1].sum() / 1e6, Y[:, 2].sum() / 1e3))
def fit(mask, title):
    a = A[mask]; yy = Y[mask]
    coef, res, rank, sv = np.linalg.lstsq(a, yy, rcond=None)
    pred = a @ coef
    r2 = 1 - ((yy - pred) ** 2).sum(axis=0) / ((yy - yy.mean(axis=0)) ** 2).sum(axis=0)
    print('%s: %d statements; the fit explains %.0f%% of the cycles\' variance, %.0f%% of the instructions\', %.0f%% of the mispredictions\'' % (title, mask.sum(), 100 * r2[0], 100 * r2[1], 100 * r2[2]))
    tot = a.sum(axis=0)
    print('    %-28s %8s %9s %9s %7s   %s' % ('', 'count', 'cycles', 'instr', 'misses', 'share of these statements\' cycles'))
    for j, nm in enumerate(names):
        if tot[j] == 0: continue
        print('    %-28s %8d %9.1f %9.1f %7.2f   %5.1f%%' % (nm, tot[j], coef[j, 0], coef[j, 1], coef[j, 2], 100 * coef[j, 0] * tot[j] / yy[:, 0].sum()))
    return coef
fit(np.ones(len(rows), dtype=bool), 'all')
fit(once, 'a key seen once')
fit(~once, 'a key seen twice or more')
