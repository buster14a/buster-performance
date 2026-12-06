#!/usr/bin/env python3
# Scratch generator of control-flow functions for test-tape-stream (#4191 slice 1): one function per unit.
import random, sys, os

def leaf(r, ctx, constants=True):
    k = r.random()
    if k < 0.7 or not constants: return r.choice(ctx['vars'] + (['g'] if r.random() < 0.15 else []))
    if k < 0.93: return str(r.choice([0, 1, 2, 3, 5, 7, 100, 255, 65536]))
    return 'g'

# truth: the value is used as a truth (no constants at its top); plain: no logical or comparison at the top.
def expr(r, d, ctx, truth=False, plain=False):
    if truth and r.random() < 0.08: return r.choice(['p', 'q'])
    if d <= 0 or r.random() < 0.22:
        return leaf(r, ctx, constants=not truth)
    k = r.random()
    if plain: k = r.choice([0.1, 0.1, 0.1, 0.85, 0.93, 0.97])
    if k < 0.30:
        ops = ['+', '-', '*', '&', '|', '^'] if plain else ['+', '-', '*', '&', '|', '^', '<', '>', '==', '!=', '<=', '>=']
        l = expr(r, d - 1, ctx)
        rr = expr(r, d - 1, ctx)
        if l.lstrip('-').isdigit() and rr.lstrip('-').isdigit(): l = r.choice(ctx['vars'])
        return '(%s %s %s)' % (l, r.choice(ops), rr)
    if k < 0.42: return '(!%s)' % expr(r, d - 1, ctx, truth=True)
    if k < 0.60: return '(%s && %s)' % (expr(r, d - 1, ctx, truth=True), expr(r, d - 1, ctx, truth=True) if r.random() < 0.93 else r.choice(['0', '1']))
    if k < 0.78: return '(%s || %s)' % (expr(r, d - 1, ctx, truth=True), expr(r, d - 1, ctx, truth=True) if r.random() < 0.93 else r.choice(['0', '1']))
    if k < 0.90: return '(%s ? %s : %s)' % (expr(r, d - 1, ctx, truth=True), expr(r, d - 1, ctx), expr(r, d - 1, ctx))
    if k < 0.95: return 'f(%s)' % expr(r, d - 1, ctx)
    return '(%s)%s' % (r.choice(['long', 'char', 'unsigned', 'short', 'unsigned char', 'int']), leaf(r, ctx, constants=False))

def cond(r, ctx):
    return expr(r, r.choice([1, 2, 2, 3]), ctx, truth=True)

def assign(r, ctx):
    return '%s = %s' % (r.choice(ctx['vars'] + ['g']), expr(r, r.choice([1, 2, 3]), ctx))

def block(r, d, ctx, n=None):
    n = n if n is not None else r.choice([1, 1, 2, 3])
    out = []
    for i in range(n):
        if ctx['free'] and r.random() < 0.3: out.append('%s:' % ctx['free'].pop())
        s = stmt(r, d, ctx, last=(i == n - 1))
        out.append(s)
    return '{ ' + ' '.join(out) + ' }'

def stmt(r, d, ctx, last=False):
    k = r.random()
    if d <= 0 or k < 0.22:
        j = r.random()
        if last and j < 0.25:
            c = []
            if ctx['loop'] > 0: c += ['break;', 'continue;']
            if ctx['switch'] > 0: c += ['break;']
            c += ['return %s;' % expr(r, 2, ctx)]
            if ctx['labels']: c += ['goto %s;' % r.choice(ctx['labels'])]
            return r.choice(c)
        if j < 0.35: return 'f(%s);' % expr(r, 2, ctx)
        if j < 0.40: return '(void)%s;' % expr(r, 2, ctx)
        return assign(r, ctx) + ';'
    if k < 0.42:
        s = 'if (%s) %s' % (cond(r, ctx), sub(r, d, ctx))
        if r.random() < 0.5: s += ' else %s' % sub(r, d, ctx)
        return s
    if k < 0.54:
        ctx['loop'] += 1; s = 'while (%s) %s' % (cond(r, ctx) if r.random() < 0.97 else '1', sub(r, d, ctx)); ctx['loop'] -= 1; return s
    if k < 0.64:
        ctx['loop'] += 1; s = 'do %s while (%s);' % (sub(r, d, ctx), cond(r, ctx) if r.random() < 0.93 else r.choice(['0', '1'])); ctx['loop'] -= 1; return s
    if k < 0.78:
        ctx['loop'] += 1
        s = 'for (%s; %s; %s) %s' % (assign(r, ctx) if r.random() < 0.8 else '', cond(r, ctx) if r.random() < 0.97 else '', assign(r, ctx) if r.random() < 0.8 else '', sub(r, d, ctx))
        ctx['loop'] -= 1; return s
    if k < 0.92:
        ctx['switch'] += 1
        saved = ctx['loop']
        n = r.choice([0, 1, 2, 3, 3, 4, 5])
        vals = r.sample([-1, 0, 1, 2, 3, 5, 9, 17, 40, 100, 1000, 70000], n)
        parts = []
        dflt = r.randrange(n + 1) if r.random() < 0.6 else -1
        for i in range(n + 1):
            if i == dflt: parts.append('default:')
            if i < n:
                parts.append('case %d:' % vals[i])
                if r.random() < 0.25: continue
            elif i != dflt: break
            body = [stmt(r, d - 1, ctx, last=False) for _ in range(r.choice([1, 1, 2]))]
            if r.random() < 0.7: body.append(r.choice(['break;', 'break;', 'return %s;' % expr(r, 1, ctx)] + (['continue;'] if saved > 0 else [])))
            parts.append(' '.join(body))
        if parts and parts[-1].endswith(':'): parts.append(';')
        ctx['switch'] -= 1
        return 'switch (%s) { %s }' % (expr(r, 2, ctx, truth=True, plain=True) if r.random() < 0.97 else '3', ' '.join(parts))
    return block(r, d - 1, ctx)

def sub(r, d, ctx):
    return block(r, d - 1, ctx) if r.random() < 0.7 else stmt(r, d - 1, ctx, last=True)

def function(r):
    labels = ['L%d' % i for i in range(r.choice([0, 0, 1, 2]))]
    nested = ['N%d' % i for i in range(r.choice([0, 0, 0, 1, 2]))]
    ctx = {'vars': ['a', 'b', 'c', 'x', 'y'], 'loop': 0, 'switch': 0, 'labels': labels + nested, 'free': list(nested)}
    body = ['int x = %s;' % expr(r, 1, {'vars': ['a', 'b', 'c']}), 'long y = %s;' % expr(r, 1, {'vars': ['a', 'b', 'c', 'x']})]
    n = r.choice([1, 2, 3, 4])
    places = sorted(r.sample(range(n + 1), min(len(labels), n + 1))) if labels else []
    li = 0
    for i in range(n):
        while li < len(places) and places[li] == i:
            body.append('%s:' % labels[li]); li += 1
        body.append(stmt(r, 3, ctx))
    while li < len(labels):
        body.append('%s:' % labels[li]); li += 1
    for l in ctx['free']: body.append('%s:' % l)
    ctx['free'] = []
    body.append('return %s;' % expr(r, 2, ctx))
    return 'int g;\nextern int f(int);\nextern int* p;\n%s fn(int a, %s b, %s c, char* q)\n{\n    %s\n}\n' % (r.choice(['int', 'long', 'unsigned char', 'int']), r.choice(['int', 'long', 'short']), r.choice(['int', 'unsigned', 'char*' if False else 'int']), '\n    '.join(body))

seed, count, out = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
os.makedirs(out, exist_ok=True)
for i in range(count):
    r = random.Random(seed * 1000003 + i)
    open(os.path.join(out, 'u%05d.c' % i), 'w').write(function(r))
