# mkorders.py CAPTURE KEPT OUT: the kinds of the statements that can be compiled away from their place (reorder.py's
# kept list: sqlite3.c's expression statements and `if` heads) as streams for the dispatch program, a byte a token,
# in orders of decreasing cost to produce:
#   source          as they come
#   sorted          by all their kinds, the whole unit
#   bN              sorted by all their kinds inside each run of N statements of the source order
#   bN-kK           inside each run of N, by their first K kinds alone, the rest in source order (a stable bucket)
#   fn              sorted by all their kinds inside each function
# orders.txt gets, a line an order, the statements' indices (among the capture's bodies) in that order.
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'trace'))
import steps
S = steps.load(sys.argv[1]); out = sys.argv[3]
I = steps.intervals(S)
kept = [int(l) for l in open(sys.argv[2])]
bodies = []; fn_of = []; fn = -1
for x in I:
    if x[0] == 'enter': fn += 1
    if x[0] == 'body': bodies.append(x); fn_of.append(fn)
kinds = {b: S.kinds[bodies[b][1]:bodies[b][2]] for b in kept}
orders = {}
orders['source'] = kept[:]
orders['sorted'] = sorted(kept, key=lambda b: kinds[b])
def batched(n, key):
    o = []
    for c in range(0, len(kept), n): o += sorted(kept[c:c + n], key=key)
    return o
for n in (64, 256, 512, 1024, 2048, 4096, 8192, 16384):
    orders['b%d' % n] = batched(n, lambda b: kinds[b])
for n in (2048, 8192):
    for k in (1, 2, 3, 4, 6, 8):
        orders['b%d-k%d' % (n, k)] = batched(n, lambda b: kinds[b][:k])
o = []; i = 0
while i < len(kept):
    j = i
    while j < len(kept) and fn_of[kept[j]] == fn_of[kept[i]]: j += 1
    o += sorted(kept[i:j], key=lambda b: kinds[b]); i = j
orders['fn'] = o
with open(out + '/orders.txt', 'w') as f:
    for name, o in orders.items():
        assert sorted(o) == sorted(kept)
        with open('%s/kept-%s.bin' % (out, name), 'wb') as g:
            for b in o: g.write(kinds[b])
        f.write(name + ' ' + ' '.join(str(b) for b in o) + '\n')
open(out + '/empty.bin', 'wb').write(bytes([12]))
print('%d statements, %d tokens, %d orders: %s' % (len(kept), sum(len(v) for v in kinds.values()), len(orders), ' '.join(orders)))
import collections
c = collections.Counter(fn_of[b] for b in kept)
v = sorted(c.values())
print('functions with such statements: %d; statements a function: median %d, mean %.1f, the largest %d; half of the statements are in functions with %d or more' %
      (len(v), v[len(v) // 2], sum(v) / len(v), v[-1], next(x for x in reversed(v) if sum(y for y in v if y >= x) >= sum(v) / 2)))
