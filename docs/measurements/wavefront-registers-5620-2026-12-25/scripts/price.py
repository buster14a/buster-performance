# price.py BASE PROGRAM,... VERSION...: a quick preview of what each version's code runs, from BASE's block and edge counts. Real runs decide.
import sys, os; S = '/tmp/claude-0/s/038137940478/scratchpad'; sys.path.insert(0, S + '/step0')
from check import *
def names_of(prog, d):
    return {'st': ['sqlite3', 'speedtest1'], 'rad': ['rad'], 'link': ['link']}.get(prog) or ([f[:-5] for f in sorted(os.listdir(d)) if f.startswith('lua_') and f.endswith('.dump')] if prog.startswith('lua') else [prog.replace('x.', '')])
def key_of(o): return ('v', o.vmop) if o.vmop >= 0 else ('x', o.where, o.at) if o.kind == 'x' else None
def shapes(f):
    out = {}
    for i, o in enumerate(f.ops):
        if o.n and key_of(o): out.setdefault(key_of(o), []).append(i)
    return out
def prepare(f, c):
    f.shape = shapes(f); c.odd = {i for i, want, t in static_check(f, c, K)}
def price(f, base, c, detail):
    # f's instructions, loads and stores with the counts C of the same function BASE; and how often a switch ran that has another form there
    tot = [0, 0, 0]; other = 0; used = {}; calls = collections.Counter(); seen = set()
    for key, ids in shapes(f).items():
        b = base.shape.get(key)
        if b and [(base.ops[i].op, base.ops[i].n) for i in b] == [(f.ops[i].op, f.ops[i].n) for i in ids]: used.update(zip(ids, b))
    for i, o in enumerate(f.ops):
        if not o.n: continue
        w = o.where
        if w == -1: n = c.runs
        elif w < f.nb:
            seg = c.seg[w]; k = min(calls[w], len(seg) - 1)
            n = seg[k] if seg and seg[k] is not None else seg[k - 1] if len(seg) > 1 else sum(c.edge[e][1] for e in c.blk_in.get(w, []))
        else: e = w - f.nb; e -= f.ne if e >= f.ne else 0; n = c.edge.get(e, (0, 0))[1]
        same = used.get(i); add = (n * o.n, n * o.rd, n * o.wr)
        if same is not None and same in c.odd: add = (c.per[same][0], c.per[same][1], c.per[same][2])
        elif o.kind == 'x' and o.at == 2 and same is None:
            if w not in seen: other += n; seen.add(w)
        for k in range(3): tot[k] += add[k]
        if 0 <= w < f.nb and o.op in c.CALLS: calls[w] += 1
        key = 'push and pop' if o.kind == 'x' and o.at == 3 else CAUSE[o.cause] if o.cause else 'folded reload' if o.kind == 'p' and o.flags & 0x40 else None
        if key:
            d = detail[key]
            for k in range(3): d[k] += add[k] if key != 'folded reload' else (0, n, 0)[k]
    return tot, other
if __name__ == '__main__':
    base, progs, vers = sys.argv[1], sys.argv[2].split(','), sys.argv[3:]
    for prog in progs:
        exe, units, syms = load(base, prog); cost, jumps, total, *_ = read_callgrind(base + '/cg.' + prog + '.1')
        for u in units:
            for f in u.fns: f.c = count_fn(f, exe, cost, jumps, K); prepare(f, f.c)
        rows = {}
        for v in [base] + vers:
            det = collections.defaultdict(lambda: [0, 0, 0]); tot = [0, 0, 0]; sw = 0; per = {}
            for u in units:
                fs = u.fns if v == base else read_dump(v + '/' + u.name + '.dump', v + '/' + u.name + '.o'); assert len(fs) == len(u.fns)
                for g, f in zip(fs, u.fns):
                    assert g.name == f.name and g.nb == f.nb and g.ne == f.ne
                    if f.c.ir[0]:
                        t, o = price(g, f, f.c, det); sw += o; per[(u.name, f.name)] = t[0]
                        for k in range(3): tot[k] += t[k]
            rows[v] = (tot, det, sw, per)
        cov = [sum(f.c.ir[k] for u in units for f in u.fns) for k in range(3)]
        print('%s: %d instructions; the model gives today %+.3f%% %+.3f%% %+.3f%%' % (prog, total[0], *[100 * (rows[base][0][k] - cov[k]) / total[k] for k in range(3)]))
        for v in vers:
            t, det, sw, per = rows[v]; b = rows[base]
            worst = sorted(((per[k] - b[3][k], k[1]) for k in per))
            print('  %-14s instr %+.2f%%  loads %+.2f%%  stores %+.2f%%  switches in another form %d' % (os.path.basename(v), *[100 * (t[k] - b[0][k]) / total[0] for k in range(3)], sw), [(n, '%+.2f' % (100 * d / total[0])) for d, n in worst[:3] + worst[-2:] if d])
            if os.environ.get('CAUSES'):
                for k in sorted(set(det) | set(b[1]), key=lambda k: -b[1][k][0]): print('      %-20s %s -> %s' % (k, ' '.join('%6.2f' % (100 * x / total[0]) for x in b[1][k]), ' '.join('%6.2f' % (100 * x / total[0]) for x in det[k])))
