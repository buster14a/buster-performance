# check.py DIR UNITS PROGRAM...: the controls on today's code, for each program of DIR
import sys, os, collections, pickle
S = '/tmp/claude-0/s/038137940478/scratchpad'; sys.path.insert(0, S + '/step0')
from count import *
K = consts(S + '/count')
def load(d, prog):
    exe = os.path.realpath(d + '/' + {'st': 'st', 'rad': 'rad', 'link': 'link'}.get(prog, 'lua' if prog.startswith('lua') else prog.replace('x.', '')))
    names = {'st': ['sqlite3', 'speedtest1'], 'rad': ['rad'], 'link': ['link']}.get(prog) or ([f[:-5] for f in sorted(os.listdir(d)) if f.startswith('lua_') and f.endswith('.dump')] if prog.startswith('lua') else [prog.replace('x.', '')])
    syms = symbols(exe); units = [Unit(n, d + '/' + n + '.dump', d + '/' + n + '.o', syms) for n in names if os.path.exists(d + '/' + n + '.dump')]
    return exe, units, syms
if __name__ == '__main__':
    d = sys.argv[1]
    for prog in sys.argv[2:]:
        exe, units, syms = load(d, prog); cost, jumps, total, objs, names, calls = read_callgrind(d + '/cg.' + prog + '.1')
        cov = [0, 0, 0]; nf = 0; flows = []; offs = []; amb = 0; ambn = 0; opens = 0; seen = set(); model = [0, 0]
        for u in units:
            for f in u.fns:
                f.c = c = count_fn(f, exe, cost, jumps, K)
                for k in range(3): cov[k] += c.ir[k]
                nf += c.ir[0] > 0
                if c.ir[0]:
                    flows += [(f.name, x) for x in flow(f, c)]; s = static_check(f, c, K); offs += [(f, x) for x in s]
                    amb += len(c.amb); ambn += sum(x[2] for x in c.amb); opens += len(c.open)
        print('%s: %d instructions, covered %d (%.2f%%), %d functions ran; loads %d of %d, stores %d of %d' % (prog, total[0], cov[0], 100 * cov[0] / total[0], nf, cov[1], total[1], cov[2], total[2]))
        print('  flow: %d blocks off; edges that share an address: %d, %d runs; blocks without a known end: %d' % (len(flows), amb, ambn, opens), flows[:4])
        kinds = collections.Counter(); runs = collections.Counter()
        rev = {v: k for k, v in K.items()}
        for f, (i, want, t) in offs:
            o = f.ops[i]; key = (o.kind if o.kind == 'x' else rev.get(o.vop if o.vop >= 0 else o.pop, o.pop), o.at if o.kind == 'x' else CAUSE[o.cause]); kinds[key] += 1; runs[key] += abs(t[0] - want * o.n)
        print('  operations that the static count does not give: %d' % len(offs)); [print('     ', k, n, runs[k]) for k, n in kinds.most_common(14)]
        rest = collections.Counter(); known = set()
        for u in units:
            for f in u.fns: known.update(range(f.base, f.base + f.bytes))
        for (ob, a), v in cost.items():
            if ob != exe or a not in known: rest[(os.path.basename(ob), names[(ob, a)])] += v[0]
        print('  not covered:', [(k, '%.2f%%' % (100 * v / total[0])) for k, v in rest.most_common(8)])
