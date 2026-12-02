#!/usr/bin/env python3
# Random invocations of function-like macros in a unit's text, compiled by two builds of the compiler (#3743's masked
# argument scan in front_expand_fast and plain plans copied by runs): the verdict (the tape path's reason for leaving,
# or none), the exit status, what is printed and the object must be the same, with -w and without.
# The macros are defined in the unit's file or in a system header (read lazily there); their bodies use their
# parameters plainly, not at all, under # and ##, twice, in braces, after a comma (Zydis's `, x`), or with a function-
# like macro's name before one (a plan that refuses). The arguments are names, numbers, strings, nothing, sums long
# enough to cross a 64-token block, parenthesized commas (nested), object-like and function-like macros' names, and
# invocations; a few invocations have too many or too few arguments, or no parenthesis. Tables of them run past a
# segment's 2,048 tokens, so that some invocations straddle a segment's end.
# Usage: invoke_fuzz.py BASE HEAD SEED COUNT
import hashlib, os, random, subprocess, sys

base, head, seed, count = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
work = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'iwork-%d' % seed)
os.makedirs(os.path.join(work, 'sys'), exist_ok=True)

HELPERS = '''#define ONE 1
#define TWO (1 + 1)
#define EMPTY
#define SQ(x) ((x) * (x))
#define ID(x) x
#define PAIR (3, 4)
#define FN ID
'''

# name: (parameters, body) for a sum context (`0 BODY ...`), valid C for any argument that is an arithmetic expression
# or nothing (each use is `(a + 0)`, a unary plus where `a` is empty).
SUM_MACROS = [
    ('P1', 'a', '+ (a + 0)'),
    ('P2', 'a, b', '+ (a + 0) - (b + 0)'),
    ('P3', 'a, b, c', '+ (a + 0) + (b + 0) * (c + 0)'),
    ('TWICE', 'a', '+ (a + 0) + (a + 0)'),
    ('UNUSED', 'a, b', '+ 7'),
    ('NONE', '', '+ 5'),
    ('LAST', 'a, b', '+ (b + 0)'),
    ('VA', 'a, ...', '+ (a + 0)'),
    ('VAR', '...', '+ (long)sizeof((long[]){ 0, __VA_ARGS__ })'),
    ('VAB', 'a, ...', '+ (a + 0) + (long)sizeof((long[]){ 0, __VA_ARGS__ })'),
    ('STRA', 'a', '+ (long)sizeof(#a)'),
    ('CATN', 'a', '+ (n ## a + 0)'),
    ('REF', 'a', '+ ID(a + 0)'),
    ('NAMEB', 'a', '+ (FN (a + 0) + 0)'),
    ('BR', 'a, b', '+ (long)sizeof((long[]){ 0, a + 0, b + 0 })'),
    ('BEFORE', 'a', '+ (SQ a + 0)'),
]
TABLE_MACROS = [
    ('ROW', 'a, b', '{ a, b }'),
    ('NM', 'x', ', x'),
    ('NM2', 'x, y', ', x, y'),
    ('KEEP', '', '{ 9, 9 }'),
]

def long_sum(r):
    n = r.choice([20, 31, 32, 33, 40, 70])   # 2n - 1 tokens: some cross a 64-token block
    return ' + '.join(['1'] * n)

def arg(r, depth=0, constant=False):
    pick = r.random()
    if pick < 0.34:
        return str(r.randint(0, 99))
    if pick < 0.44:
        return '1 + 1' if constant else r.choice(['v', 'w', 'v + w', '-v', '(v)'])
    if pick < 0.50:
        return ''
    if pick < 0.56:
        return long_sum(r)
    if pick < 0.61 and depth < 2:
        return '(%s + 1)' % (arg(r, depth + 1, constant) or '1') if constant else '(v ? %s : 3)' % (arg(r, depth + 1, constant) or '2')
    if pick < 0.67:
        return r.choice(['ONE', 'TWO', 'EMPTY 3', '(ONE)'])
    if pick < 0.73 and depth < 2:
        return 'SQ(%s)' % (arg(r, depth + 1, constant) or '2')
    if pick < 0.76:
        return '"s"[0]' if not constant else '\'s\''
    if pick < 0.80 and depth < 2:
        return '((%s))' % (arg(r, depth + 1, constant) or '5')
    if pick < 0.84:
        return r.choice(['sizeof(long)', '(long)1', 'ID(4)', 'ID (5)'])
    if pick < 0.843 and not constant:
        return '(v, w)'                   # a comma inside parentheses (-Wunused-value)
    return str(r.randint(100, 999)) + r.choice(['', 'u', 'L'])

def invocation(r, macros, bad):
    name, params = r.choice(macros)[:2]
    count = 0 if params == '' else len(params.split(', '))
    variadic = params.endswith('...')
    n = count
    if variadic:
        n = count - 1 + r.choice([0, 0, 1, 2, 3])
    if bad:
        n += r.choice([-1, 1])            # the engine refuses (or takes, for a variadic one)
    args = [arg(r) for _ in range(max(n, 0))]
    if name in ('VAR', 'VAB'):
        args = [a if a != '' or i == 0 and name == 'VAB' else '1' for i, a in enumerate(args)]
    if name == 'CATN':
        args = [r.choice(['1', '2', '3'])]
    if name == 'BEFORE':
        args = ['(%s)' % (arg(r) or '6')]
    if name == 'NONE' and not bad:
        args = []
    space = r.choice(['', '', ' ', '\n'])
    return '%s%s(%s)' % (name, space, ', '.join(args))

def make_unit(r):
    in_system = r.random() < 0.4
    defs = HELPERS
    for name, params, body in SUM_MACROS + TABLE_MACROS:
        if r.random() < 0.9:
            defs += '#define %s(%s) %s\n' % (name, params, body)
        else:
            defs += '#define %s(%s) %s %s\n' % (name, params, body, r.choice(['+ 0', '+ ONE', '']))
    text = 'static long v = 1, w = 2, n1 = 10, n2 = 20, n3 = 30;\n'
    if in_system:
        header = defs
        text += '#include <defs.h>\n'
    else:
        header = '\n'
        text += '#include <defs.h>\n' + defs
    funcs = []
    bad_unit = r.random() < 0.05
    for k in range(r.randint(1, 4)):
        terms = []
        for t in range(r.randint(1, 60)):
            terms.append(invocation(r, SUM_MACROS, bad_unit and r.random() < 0.05))
        text += 'static long F%d(void)\n{\n    return 0 %s;\n}\n' % (k, ' '.join(terms))
        funcs.append('F%d()' % k)
    if r.random() < 0.7:
        # A table: one row a line, long enough that some invocations straddle a segment's end.
        rows = []
        for i in range(r.randint(10, 400)):
            row = '{ %d' % i
            for c in range(r.randint(1, 12)):
                name = r.choice(['NM', 'NM', 'NM', 'NM2'])
                if name == 'NM':
                    if r.random() < 0.9:
                        value = r.choice(['%d' % c, '0x%X' % (i * c), 'ONE', '(2)', '1 + 1', 'SQ(3)'])
                    else:
                        value = arg(r, constant=True) or '7'
                    row += ' NM(%s)' % value
                else:
                    row += ' NM2(%d, %s)' % (c, r.choice(['1', 'ONE', '(2)', long_sum(r)]))
            rows.append(row + ' }')
        width = max(row.count(',') + row.count('NM(') + 2 * row.count('NM2(') + 1 for row in rows) + 2
        text += 'static const long T[][%d] = {\n  %s\n};\n' % (width, ',\n  '.join(rows))
        funcs.append('T[%d][1]' % (len(rows) - 1))
    if r.random() < 0.3:
        text += 'static const long R[][2] = { ROW(1, 2), ROW(ONE, 3), KEEP(), ROW((4), %s) };\n' % (arg(r, constant=True) or '5')
        funcs.append('R[1][0]')
    text += 'long run(void)\n{\n    return %s;\n}\n' % ' + '.join(funcs)
    return header, text

def compile_with(compiler, source, quiet, tag):
    obj = os.path.join(work, tag + '.o')
    bails = os.path.join(work, tag + '.bails')
    for path in (obj, bails):
        if os.path.exists(path):
            os.remove(path)
    env = dict(os.environ, BUSTER_TEST_TAPE_BAILS=bails)
    try:
        p = subprocess.run([compiler, '-c', '--tape'] + (['-w'] if quiet else []) + ['-isystem', os.path.join(work, 'sys'), '-o', obj, source], env=env, capture_output=True, timeout=TIMEOUT)
    except subprocess.TimeoutExpired:
        return ('timeout', '', 'none', '')
    reason = open(bails, errors='replace').read().split('\t')[0] if os.path.exists(bails) else ''
    digest = hashlib.sha256(open(obj, 'rb').read()).hexdigest() if os.path.exists(obj) else 'none'
    return (p.returncode, reason, digest, p.stderr.decode(errors='replace').replace(tag, 'X'))

# BUSTER_FUZZ_STOP: stop after that many differences (a planted fault's campaign needs one); BUSTER_FUZZ_TIMEOUT: a
# compile's seconds (one that takes longer is a difference).
STOP = int(os.environ.get('BUSTER_FUZZ_STOP', '0'))
TIMEOUT = int(os.environ.get('BUSTER_FUZZ_TIMEOUT', '60'))
r = random.Random(seed)
written = written_quiet = left = differ = 0
reasons = {}
for n in range(count):
    if STOP and differ >= STOP:
        count = n
        break
    header, text = make_unit(r)
    open(os.path.join(work, 'sys', 'defs.h'), 'w').write(header)
    source = os.path.join(work, 'unit.c')
    open(source, 'w').write(text)
    for quiet in (False, True):
        a = compile_with(base, source, quiet, 'base')
        b = compile_with(head, source, quiet, 'head')
        if a != b:
            differ += 1
            keep = os.path.join(work, 'differ-%d-%d%s.c' % (seed, n, '-w' if quiet else ''))
            open(keep, 'w').write('/* defs.h:\n' + header.replace('*/', '* /') + '*/\n' + text)
            print('DIFFER %s: base %r head %r' % (os.path.basename(keep), a[:3], b[:3]))
            print('   base stderr: %s' % a[3][:300].replace('\n', ' | '))
            print('   head stderr: %s' % b[3][:300].replace('\n', ' | '))
        if quiet and a[1] == '' and a[0] == 0:
            written_quiet += 1
        if not quiet:
            if a[1] == '' and a[0] == 0:
                written += 1
            else:
                left += 1
                key = a[1] if a[1] else 'status %d' % a[0]
                reasons[key] = reasons.get(key, 0) + 1
print('seed %d: %d units, %d written by the path (%d with -w), %d left or failed, %d differ' % (seed, count, written, written_quiet, left, differ))
for key, value in sorted(reasons.items(), key=lambda kv: -kv[1])[:8]:
    print('   %5d %s' % (value, key[:150]))
