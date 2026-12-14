import sys, bisect
sys.path.insert(0,'/home/user/work/bin')
from dump import load, at
# loopcost.py A.dump B.dump: natural loops (iterative dominators), transitions per loop in A and B, back-edge mismatches
def doms(B):
    n = max(B) + 1
    order = sorted(B)
    dom = {b: set(order) for b in order}
    dom[0] = {0}
    changed = True
    while changed:
        changed = False
        for b in order:
            if b == 0: continue
            ps = [p for p in B[b]['preds']]
            new = set.intersection(*[dom[p] for p in ps]) if ps else set()
            new = new | {b}
            if new != dom[b]:
                dom[b] = new; changed = True
    return dom
def analyze(f, dom):
    B = f['blocks']
    starts = sorted((b['start'], k) for k, b in B.items()); bs = [s for s, _ in starts]
    def block_of(p): return starts[bisect.bisect_right(bs, p) - 1][1]
    loops = {}
    for h in B:
        latches = [p for p in B[h]['preds'] if h in dom[p]]
        if not latches: continue
        body = {h}; stack = [p for p in latches if p != h]
        body |= set(stack)
        while stack:
            x = stack.pop()
            for p in B[x]['preds']:
                if p not in body: body.add(p); stack.append(p)
        loops[h] = (latches, body)
    inner = {h for h, (l, body) in loops.items() if not any(x != h and x in loops for x in body)}
    w = {}
    for h, (l, body) in loops.items():
        for x in body: w[x] = max(w.get(x, 0), 8 if h in inner else 1)
    trans = {}
    for v, val in f['values'].items():
        for (i, s, e, frags) in val['ivs']:
            for k in range(1, len(frags)):
                if frags[k-1][1][0] != frags[k][1][0]:
                    b = block_of(frags[k][0])
                    trans[b] = trans.get(b, 0) + 1
    return loops, inner, w, trans
a, b = load(sys.argv[1]), load(sys.argv[2])
dom = doms(a['blocks'])
la, ia, wa, ta = analyze(a, dom)
lb, ib, wb, tb = analyze(b, dom)
ca = sum(wa.get(x, 0) * n for x, n in ta.items()); cb = sum(wa.get(x, 0) * n for x, n in tb.items())
print('cost A', ca, 'B', cb)
for h in sorted(ia):
    latches, body = la[h]
    na = sum(ta.get(x, 0) for x in body); nb = sum(tb.get(x, 0) for x in body)
    # back-edge mismatches
    def mism(f):
        c = 0
        for p in latches:
            pe = f['blocks'][p]['end'] - 1; hs = f['blocks'][h]['start']
            for v in f['values']:
                x, y = at(f, v, pe), at(f, v, hs)
                if x and y and x != y and not y.startswith('m'): c += 1
        return c
    ma, mb = mism(a), mism(b)
    if na != nb or ma != mb:
        print('innermost loop h=B%d latches=%s size=%d: transitions %d -> %d, back-edge mismatches %d -> %d' % (h, latches, len(body), na, nb, ma, mb))
def full(f, loops, inner, w):
    B = f['blocks']
    starts = sorted((b['start'], k) for k, b in B.items()); bs = [s for s, _ in starts]
    def block_of(p): return starts[bisect.bisect_right(bs, p) - 1][1]
    c = 0
    for v, val in f['values'].items():
        for (i, s, e, frags) in val['ivs']:
            for k in range(1, len(frags)):
                if frags[k-1][1][0] != frags[k][1][0]:
                    c += w.get(block_of(frags[k][0]), 0)
    t = c
    for h, (latches, body) in loops.items():
        for p in latches:
            pe = B[p]['end'] - 1; hs = B[h]['start']
            for v in f['values']:
                x, y = at(f, v, pe), at(f, v, hs)
                if x and y and x != y: c += w.get(h, 0)
            j = B[h]['preds'].index(p)
            for (phi, ops) in B[h]['phis']:
                o = ops[j]
                if o >= 0:
                    x, y = at(f, o, pe), at(f, phi, hs)
                    if x and y and x != y: c += w.get(h, 0)
    return t, c
print('full A', full(a, la, ia, wa), 'B', full(b, la, ia, wa))
