# scalefuzz.py BASE NEW COUNT SEED [batch]: units in which the NUMBER of everything varies (functions that wait, types, members, constants, labels, cases,
# strings, macros, headers, nesting), 0 to a few thousand, all mixed. Object, message and exit code of NEW against BASE's: buster-cc and buster-opt -O0, -O1, -O2.
# The generators before this one vary the forms and have few of each, so nothing in them is large enough for a table to grow or for memory to be shared.
import random, subprocess, sys, os, hashlib
from concurrent.futures import ThreadPoolExecutor
BASE, NEW, COUNT, SEED = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
BATCH = len(sys.argv) > 5
B = '/root/w/bin/'; W = '/dev/shm/uq/sc/%d' % os.getpid(); os.makedirs(W, exist_ok=True)

def few(r, top):
    k = r.random()
    if k < .35: return 0
    if k < .6: return r.randint(1, 6)
    if k < .85: return min(top, max(1, (1 << r.randint(3, 11)) + r.randint(-2, 2)))
    return r.randint(1, top)

def cexpr(r, d):  # an integer constant that needs the general reader now and then
    if d <= 0: return r.choice(['%d', '(int)%d.5', '(char)%d', '0x%dU', "'a' + %d", '(int)sizeof(char[%d])', '%dL']) % r.randint(1, 9)
    k = r.random()
    if k < .5: return '(%s %s %s)' % (cexpr(r, 0), r.choice('+*-|^&'), cexpr(r, d - 1))
    if k < .65: return '(%s ? %s : %s)' % (cexpr(r, 0), cexpr(r, d - 1), cexpr(r, 0))
    if k < .8: return '(int)(%s)' % cexpr(r, d - 1)
    if k < .9: return '(%s && %s)' % (cexpr(r, 0), cexpr(r, d - 1))
    return '(%s << 1)' % cexpr(r, d - 1)

def body(r, i, names, S, E, D):
    o = []; v = ['a']
    for j in range(r.choice([0, 1, 2, 3, 5, 9, few(r, 300)])):
        t = r.choice(['int', 'long', 'char', 'unsigned', 'double', 'float', 'short', 'int *', 'long double', '_Bool'])
        if S and r.random() < .2: o.append('struct S%d s%d; s%d.m0 = a;' % (r.randrange(S), j, j)); continue
        if r.random() < .08: o.append('char b%d[(a & 7) + %s]; a += sizeof b%d; b%d[0] = 1;' % (j, r.randint(1, 9), j, j)); continue
        if t == 'int *': o.append('int *v%d = &a; a += *v%d;' % (j, j)); continue
        o.append('%s v%d = (%s)%s;' % (t, j, t, r.choice([r.choice(v), cexpr(r, r.choice([0, 1, 3, D]))]))); v.append('(int)v%d' % j)
    k = r.random()
    if k < .15:
        n = max(1, few(r, 1500)); o.append('switch (a) {'); o += ['case %d: a += %d; break;' % (q * r.choice([1, 1, 3]) if False else q, r.randint(1, 99)) for q in range(n)]; o.append('default: a = %s; }' % cexpr(r, D))
    elif k < .25:
        n = max(1, few(r, 400)); o += ['L%d: if (a == %d) { a += 3; goto L%d; }' % (q, q, r.randrange(n)) for q in range(n)]
    elif k < .33:
        n = max(1, few(r, 200)); o.append('static const void *t[] = { %s };' % ', '.join('&&M%d' % q for q in range(n))); o.append('if (a < %d) goto *t[a & 0];' % n); o += ['M%d: a += %d;' % (q, q) for q in range(n)]
    elif k < .45:
        n = max(1, few(r, 600)); o += ['{ struct T { char c[%d]; } x; a += sizeof x; x.c[0] = a; a ^= x.c[0]; }' % r.randint(1, 60) for q in range(n)]
    elif k < .55:
        n = max(1, few(r, 1000)); o += ['a += "%s"[a & 3];' % ''.join(r.choice('abcdefgh') for _ in range(r.randint(4, 40))) for q in range(n)]
    elif k < .62:
        n = max(1, few(r, 120)); o.append('{ ' * n + 'a += 1;' + ' }' * n)
    elif k < .7: o.append('for (int i = 0; i < %s; ++i) a += i * %d;' % (cexpr(r, 1), i))
    elif k < .76: o.append('a += ({ int z = a; z * %s; });' % cexpr(r, 1))
    elif k < .82: o.append('static int w[%s & 15 | 1]; w[0] += a; a ^= w[0];' % cexpr(r, D))
    elif k < .86: o.append('int x = 0; __atomic_fetch_add(&x, a, (int)(%d.0)); a = x;' % r.choice([0, 5]))
    elif k < .9: o.append('_Static_assert(%s != 987654321, ""); { int q[sizeof(char[(%s & 7) + 1])]; q[0] = a; a += q[0]; }' % (cexpr(r, D), cexpr(r, D)))
    elif k < .94: n = max(1, few(r, 500)); o.append('a += ' + ' + '.join('(a ^ %d)' % r.randint(0, 9) for _ in range(n)) + ';')
    if E and r.random() < .4: o.append('a += E%d;' % r.randrange(E))
    for nm in r.sample(names, min(len(names), r.choice([0, 0, 1, 1, 2]))): o.append('a += %s(a);' % nm)
    o.append('return a;'); return ' '.join(o)

def short(r, i, names, D):
    c = cexpr(r, r.choice([0, 1, 2, D])); k = r.randrange(12); call = ''.join('a += %s(a); ' % nm for nm in r.sample(names, min(len(names), r.choice([0, 1, 1, 2]))))
    return ['', 'char b[a]; char (*p)[sizeof b + (%s & 63)]; a += sizeof *p; ' % c, 'char b[(%s & 7) + 1]; b[0] = a; a = b[0]; ' % c, 'switch (a) { case %s: a = 1; } ' % c,
            'static int w = %s; a += w++; ' % c, 'enum { K = %s }; a += K; ' % c, 'struct { int x : (%s & 7) + 1; } s; s.x = a; a = s.x; ' % c, '_Static_assert(%s != 123456789, ""); ' % c,
            'if (a > 3) goto L; a += %s; L:; ' % c, 'a += "abc%d"[a & 3]; ' % i, 'int q[] = { [%s & 3] = a, 2 }; a += q[0]; ' % c, 'a += __builtin_constant_p(%s) + sizeof(int[(%s & 3) + 1]); ' % (c, c)][k] + call + 'return a;'

def unit(seed):
    r = random.Random(seed); D = r.choice([1, 2, 5, 12, 40]); h = []; o = []
    T, S, E, M, G, I, F, X = [few(r, t) for t in (1500, 700, 2500, 1500, 1200, 700, 200, 1500)]
    if I and r.random() < .5: I = r.randint(60, 140)
    lean = r.random() < .7
    if lean:  # few kinds of things in one unit and short bodies: small units place their tables elsewhere
        keep = r.sample(range(8), r.choice([1, 1, 2, 3])); T, S, E, M, G, I, F, X = [n if q in keep else 0 for q, n in enumerate((T, S, E, M, G, I, F, X))]
        T, S, E, M, G, X = [min(n, r.choice([40, 300, 3000])) for n in (T, S, E, M, G, X)]; I = I or r.choice([0, r.randint(1, 260)]); F = min(F, 40)
    o += ['typedef %s T%d;' % (r.choice(['int', 'long', 'char *', 'struct { int x; }', 'int (*)(int)', 'double']) if q % 3 else 'int', q) if not (q % 3 and False) else '' for q in range(T)]
    o = [l.replace('int (*)(int) T', 'int (*T').replace('typedef int (*T%s;' % '', 'typedef int (*T') for l in o]
    o = [l if 'int (*T' not in l else l.replace(';', ')(int);') for l in o]
    for q in range(S):
        n = r.choice([1, 2, 3, 6, few(r, 200) or 1])
        o.append('struct S%d { int m0; %s };' % (q, ' '.join(r.choice(['int m%d;', 'char m%d[3];', 'int m%d : 5;', 'double m%d;', 'struct { char y; } m%d;', 'int *m%d;']) % (j + 1) for j in range(n))))
    if E: o.append('enum { %s };' % ', '.join('E%d%s' % (q, '' if r.random() < .8 else ' = %s' % cexpr(r, r.choice([0, 1, D]))) for q in range(E)))
    o += [r.choice(['#define A%d(x) ((x) + %d)', '#define A%d %d', '#define A%d(x) A0 x %d', '#define A%d(x, ...) x __VA_ARGS__ %d']) % (q, r.randint(0, 99)) for q in range(M)]
    o += ['extern int x%d(int, char *);' % q for q in range(X)]
    o += [r.choice(['static int g%d[] = { 1, 2, %s };', 'int g%d = %s;', 'const char *g%d = "s" + (%s & 1);', 'double g%d = %s;', 'struct { int a; char b[4]; } g%d = { %s, "ab" };', 'static long g%d __attribute__((used)) = %s;']) % (q, cexpr(r, r.choice([0, 1, D]))) for q in range(G)]
    if r.random() < .4 and len(o) > 4:
        n = r.randint(1, 5); c = [o[j::n] for j in range(n)] if r.random() < .1 else [o]
        h = c; o = ['#include "%d_h%d.h"' % (seed, j) for j in range(len(c))]
    names = ['i%d' % q for q in range(I)]; order = list(range(I)); r.shuffle(order)
    kind = r.choice(['static inline', 'static inline', 'inline', 'static', 'extern inline __attribute__((gnu_inline))'])
    k2 = 'static inline' if kind.startswith('extern') else kind
    o += ['%s int i%d(int a);' % (k2, q) for q in range(I)]
    for q in order: o.append('%s int i%d(int a) { %s }' % (k2, q, short(r, q, names[q + 1:], D) if lean else body(r, q, names[q + 1:], S, E, D) if I < 200 or r.random() < .1 else 'return a + %s;' % (cexpr(r, r.choice([0, 1, D])) if r.random() < .5 else 'i%d(a)' % min(q + 1, I - 1) if q + 1 < I else '1')))
    for q in range(max(F, 1)): o.append('int f%d(int a) { %s }' % (q, body(r, q, names + ['f%d' % j for j in range(q)], S, E, D)))
    return '\n'.join(o) + '\n', ['\n'.join(x) + '\n' for x in h]

def run(c):
    p = subprocess.run(['timeout', '-s', 'KILL', '30'] + c, capture_output=True, cwd=W)
    return p.returncode, p.stderr
def digest(f):
    try:
        d = open(W + '/' + f, 'rb').read(); os.unlink(W + '/' + f); return hashlib.md5(d).hexdigest()
    except OSError: return None
def one(seed):
    text, hs = unit(seed); f = '%d.c' % seed; open(W + '/' + f, 'w').write(text)
    for j, h in enumerate(hs): open(W + '/%d_h%d.h' % (seed, j), 'w').write(h)
    bad = []; ok = 0
    for name, tool in (('cc', ['buster-cc', '-w']), ('o0', ['buster-opt', '-O0', '-w']), ('o1', ['buster-opt', '--wf-opt', '-O1', '-w']), ('o2', ['buster-opt', '--wf-opt', '-O2', '-w'])):
        res = []
        for b in (BASE, NEW):
            rc, msg = run([B + b + '/' + tool[0]] + tool[1:] + ['-c', f, '-o', '%d.%s.o' % (seed, name)]); res.append((rc, msg, digest('%d.%s.o' % (seed, name))))
        ok += res[0][0] == 0
        if res[0] != res[1]: bad.append((name, res[0][0], res[1][0], res[0][1][:120], res[1][1][:160]))
    if not bad:
        os.unlink(W + '/' + f)
        for j in range(len(hs)): os.unlink(W + '/%d_h%d.h' % (seed, j))
    return seed, ok, bad
def group(seed):  # six files in one process, twice as many orders as files
    r = random.Random(seed); fs = []
    for q in range(6):
        text, hs = unit(seed * 10 + q); fs.append('%d.c' % (seed * 10 + q)); open(W + '/' + fs[-1], 'w').write(text)
        for j, h in enumerate(hs): open(W + '/%d_h%d.h' % (seed * 10 + q, j), 'w').write(h)
    bad = []; ok = 0
    for name, tool in (('cc', ['buster-cc', '-w']), ('o0', ['buster-opt', '-O0', '-w']), ('o1', ['buster-opt', '--wf-opt', '-O1', '-w']), ('o2', ['buster-opt', '--wf-opt', '-O2', '-w'])):
        r.shuffle(fs); res = []
        for b in (BASE, NEW):
            d = W + '/%d.%s.%s' % (seed, name, b); os.makedirs(d, exist_ok=True)
            p = subprocess.run(['timeout', '-s', 'KILL', '60', B + b + '/' + tool[0]] + tool[1:] + ['-c'] + ['../' + f for f in fs], capture_output=True, cwd=d)
            res.append((p.returncode, p.stderr, [digest(os.path.relpath(d + '/' + f[:-2] + '.o', W)) for f in fs])); os.rmdir(d)
        ok += res[0][0] == 0
        if res[0] != res[1]: bad.append((name, res[0][0], res[1][0], res[0][1][:120], res[1][1][:160], fs[:]))
    if not bad:
        for f in fs:
            os.unlink(W + '/' + f)
            for j in range(6):
                try: os.unlink(W + '/%s_h%d.h' % (f[:-2], j))
                except OSError: break
    return seed, ok, bad
with ThreadPoolExecutor(4) as ex: R = list(ex.map(group if BATCH else one, range(SEED, SEED + COUNT)))
for s, ok, bad in R:
    if bad: print('BAD', W + '/%d.c' % s, bad[:4])
print(COUNT, 'units, accepted compiles', sum(ok for _, ok, _ in R), 'of', 4 * COUNT, ', units that differ', sum(1 for r in R if r[2]))
