# timed2.py DIR RESULTS ROUND PLAIN_CYCLES PLAIN_INSTRUCTIONS TEMPLATES: what the tape generator spends on the
# statement bodies that have a template with code, by how many instances the template has (stamp.c's classes),
# from the timed marks; and on every body by what a template design could do with it.
import collections, sys
import steps
S = steps.load(sys.argv[1])
R = sys.argv[2]; rnd = sys.argv[3]
I = steps.intervals(S)
def col(event, plain):
    v = [float(l) for l in open('%s/marks-%s-%s.txt' % (R, event, rnd)) if not l.startswith('#')]
    over = (sum(v) - plain) / len(v) if plain else 0.0
    return [x - over for x in v]
CY = col('cycles', float(sys.argv[4])); IN = col('instructions', float(sys.argv[5])); MI = col('misses', 0)
T = sys.argv[6]
tcount = {}; tlen = {}
for l in open(T + '/templates.txt'):
    if l[0] == 'T':
        p = l.split(); tcount[int(p[1])] = int(p[2]); tlen[int(p[1])] = int(p[4])
body_idx = [i for i, x in enumerate(I) if x[0] == 'body']
bodies = [tuple(int(v) for v in l.split()) for l in open(T + '/bodies.txt')]
assert len(bodies) == len(body_idx)
TOT = (sum(CY), sum(IN), sum(MI))
def row(name, idx):
    if not idx: return
    c = sum(CY[i] for i in idx); n = sum(IN[i] for i in idx); m = sum(MI[i] for i in idx); t = sum(I[i][2] - I[i][1] for i in idx)
    print('  %-34s %6d bodies %7d tokens  %6.2f M cycles (%4.1f%% of the generator) %6.2f M instr %6.1f K misses | a body: %6.1f cycles %6.1f instr %5.2f misses | a token: %5.1f cycles'
          % (name, len(idx), t, c / 1e6, 100 * c / TOT[0], n / 1e6, m / 1e3, c / len(idx), n / len(idx), m / len(idx), c / t))
print('the tape generator on the bodies with a template with code, by the template\'s instances')
classes = [('256 or more', 256, 10**9), ('64 to 255', 64, 255), ('16 to 63', 16, 63), ('4 to 15', 4, 15), ('2 to 3', 2, 3)]
allc = []
for name, lo, hi in classes:
    idx = [body_idx[j] for j, b in enumerate(bodies) if b[5] and tlen[b[5]] > 0 and lo <= tcount[b[5]] <= hi]
    allc += idx; row(name, idx)
row('all', allc)
print('every body by what a template could do with it')
seen = set(); first = []; rep = []; nocode = []; none = []
for j, b in enumerate(bodies):
    i = body_idx[j]
    if b[5] == 0: none.append(i)
    elif tlen[b[5]] == 0: nocode.append(i)
    elif b[5] in seen: rep.append(i)
    else: seen.add(b[5]); first.append(i)
row('no template (its key is seen once)', none)
row('a template without code', nocode)
row('a template\'s first instance', first)
row('a template\'s later instances', rep)
