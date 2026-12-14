# mkstreams.py CAPTURE TEMPLATES OUT: the statement bodies' token kinds as streams for the dispatch program, a byte
# a token: every body in source order, sorted by their kinds (so that a statement follows the one most like it at
# its start), and in a fixed random order; then the same three for the bodies whose key is seen once (no template),
# and for the others. Two more orders: sorted by the first eight kinds alone, and sorted inside windows.
import random, sys
import os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'trace'))
import steps
S = steps.load(sys.argv[1]); T = sys.argv[2]; out = sys.argv[3]
I = steps.intervals(S)
bodies = [x for x in I if x[0] == 'body']
tpl = [int(l.split()[5]) for l in open(T + '/bodies.txt')]
assert len(tpl) == len(bodies)
def write(name, items):
    with open('%s/%s.bin' % (out, name), 'wb') as f:
        for x in items: f.write(S.kinds[x[1]:x[2]])
    print('%-16s %6d statements %7d tokens' % (name, len(items), sum(x[2] - x[1] for x in items)))
sets = {'all': bodies, 'once': [x for x, t in zip(bodies, tpl) if t == 0], 'repeated': [x for x, t in zip(bodies, tpl) if t != 0]}
for name, items in sets.items():
    write(name + '-source', items)
    write(name + '-sorted', sorted(items, key=lambda x: S.kinds[x[1]:x[2]]))
    r = items[:]; random.Random(3743).shuffle(r)
    write(name + '-shuffled', r)
    write(name + '-sorted8', sorted(items, key=lambda x: S.kinds[x[1]:min(x[2], x[1] + 8)]))   # by their first eight kinds, the rest in source order
    w = []
    for c0 in range(0, len(items), 2048): w += sorted(items[c0:c0 + 2048], key=lambda x: S.kinds[x[1]:x[2]])
    write(name + '-windowed', w)             # sorted inside each run of 2,048 statements of the source order
open(out + '/empty.bin', 'wb').write(bytes([12]))
