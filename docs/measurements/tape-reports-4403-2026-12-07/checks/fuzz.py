import random, subprocess, os, sys, concurrent.futures
B = os.path.expanduser('~/.local/share/opencode/worktree/11a4cd/quick-otter/build/compiler')
CLANG = os.path.expanduser('~/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang')
seed = int(sys.argv[1]); n = int(sys.argv[2])
rng = random.Random(seed)
V = ['a', 'b', 'c', 'd']
def prim(d):
    r = rng.random()
    if r < 0.45 or d <= 0: return rng.choice(V)
    if r < 0.55: return '(' + expr(d - 1) + ')'
    if r < 0.62: return rng.choice(['(T)', '(long)', '(unsigned long)', '(T) ', '( long )']) + prim(d - 1)
    if r < 0.70: return rng.choice(['-', '~', '!', '+', '- ', '~ ']) + prim(d - 1)
    if r < 0.75: return 'g(' + expr(d - 1) + ')'
    if r < 0.80: return 'v[' + expr(d - 1) + ']'
    if r < 0.83: return 'sizeof ' + prim(d - 1)
    if r < 0.86: return rng.choice(['sizeof(T)', 'sizeof(long)', '_Alignof(T)'])
    if r < 0.89: return rng.choice(V) + rng.choice(['++', '--'])
    if r < 0.92: return 'h(' + expr(d - 1) + ', ' + expr(d - 1) + ')'
    if r < 0.95: return 's->m'
    if r < 0.97: return '*v'
    return rng.choice(['1', '2UL', '3'])
OPS = ['+', '-', '<<', '>>', '+', '-', '<<', '>>', '*', '|', '^', '&']
def expr(d):
    e = prim(d)
    k = rng.choice([0, 1, 1, 2, 2, 3])
    for _ in range(k):
        sp = rng.choice(['', ' ', ' ', '  ', '\t'])
        e = e + sp + rng.choice(OPS) + rng.choice(['', ' ', ' ']) + prim(d)
    if d > 0 and rng.random() < 0.08:
        e = e + ' ? ' + expr(d - 1) + ' : ' + expr(d - 1)
    return e
HEAD = 'typedef long T; struct S { long m; }; long g(long); long h(long, long);\n'
def one(i):
    forms = ['    return %s;\n', '    long x = %s;\n    return x;\n', '    if (%s) return 1;\n    return 0;\n', '    a = %s;\n    return a;\n', '    return g(%s);\n']
    text = HEAD + 'long f%d(long a, long b, long c, long d, long* v, struct S* s)\n{\n' % i + units[i] + '}\n'
    src = 'u%d.c' % i
    open(src, 'w').write(text)
    bails = 'u%d.bails' % i
    if os.path.exists(bails): os.remove(bails)
    env = dict(os.environ); env['BUSTER_TEST_TAPE_BAILS'] = bails
    t = subprocess.run([B, '-c', src, '-o', 'u%d.o' % i], stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)
    c = subprocess.run([CLANG, '-c', src, '-o', '/dev/null'], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    left = open(bails).read().split('\t')[0] if os.path.exists(bails) else ''
    same = t.returncode == c.returncode and t.stderr == c.stderr
    full_same = True
    if not same and left == '':
        nt = subprocess.run([B, '--no-tape', '-c', src, '-o', 'u%d.n.o' % i], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        full_same = nt.returncode == t.returncode and nt.stderr == t.stderr
        os.remove('u%d.n.o' % i) if os.path.exists('u%d.n.o' % i) else None
    shift = b'shift-op-parentheses' in c.stderr
    keep = not same
    if not keep:
        for f in (src, 'u%d.o' % i, bails):
            if os.path.exists(f): os.remove(f)
    return (same, left, shift, c.returncode, i, t.stderr, c.stderr, full_same)
units = []
for i in range(n):
    f = rng.choice(['    return %s;\n', '    long x = %s;\n    return x;\n', '    if (%s) return 1;\n    return 0;\n', '    a = %s;\n    return a;\n', '    return g(%s);\n', '    while (%s) { a -= 1; }\n    return a;\n'])
    units.append(f % expr(3))
with concurrent.futures.ThreadPoolExecutor(max_workers=int(os.environ.get('CORES', '4'))) as ex:
    res = list(ex.map(one, range(n)))
tape_said = sum(1 for r in res if r[1] == '' and r[2] and r[3] == 0)
tape_quiet = sum(1 for r in res if r[1] == '' and not r[2] and r[3] == 0)
diff_tape = [r for r in res if not r[0] and r[1] == '' and not r[7]]
pre = [r for r in res if not r[0] and r[1] == '' and r[7]]
diff_full = [r for r in res if not r[0] and r[1] != '']
reasons = {}
for r in res:
    if r[1]: reasons[r[1]] = reasons.get(r[1], 0) + 1
print('seed', seed, 'units', n, 'clang errors', sum(1 for r in res if r[3] != 0), 'with the shift warning', sum(1 for r in res if r[2]), 'said by the path', tape_said, 'written silently', tape_quiet,
      'DIFF where the path wrote and the full pipeline prints otherwise', len(diff_tape), 'where both print the same, not clang\'s', len(pre), 'diff where the full pipeline wrote', len(diff_full))
for k, v in sorted(reasons.items(), key=lambda x: -x[1])[:8]: print('  %5d %s' % (v, k))
for r in diff_tape[:3]:
    print('--- u%d.c' % r[4]); print(open('u%d.c' % r[4]).read()); print(r[5].decode()); print('--- clang'); print(r[6].decode())
import re
other = {}
for r in pre:
    for w in set(re.findall(rb'\[(-W[a-z-]+)\]', r[6])) - set(re.findall(rb'\[(-W[a-z-]+)\]', r[5])): other[w] = other.get(w, 0) + 1
print('  warnings clang alone gives there:', other)
