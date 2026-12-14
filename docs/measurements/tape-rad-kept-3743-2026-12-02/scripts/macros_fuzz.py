#!/usr/bin/env python3
# Random units of macro definitions and uses compiled by two builds of the compiler (#3743's lazy function-like
# macros): the verdict (the tape path's reason for leaving, or none), the exit status, what is printed and the object
# must be the same, with -w and without. Where the tree before leaves and the tree after writes, the full pipeline
# (--no-direct) must print nothing for the unit: the later tree may only take a unit no one says anything of.
# Usage: macros_fuzz.py BASE HEAD SEED COUNT
import hashlib, os, random, subprocess, sys

base, head, seed, count = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
work = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'mwork-%d' % seed)
os.makedirs(work, exist_ok=True)

def make_unit(r):
    names = ['M%d' % i for i in range(r.randint(2, 9))]
    arity = {n: r.choice([0, 0, 1, 1, 2, 2, 3, None]) for n in names}   # None: object-like
    lines = []
    defined = {}
    def body(n):
        params = ['p%d' % k for k in range(arity[n] or 0)]
        items = []
        for k in range(r.randint(1, 6)):
            pick = r.random()
            if pick < 0.3 and params:
                items.append('(' + r.choice(params) + ')')
            elif pick < 0.5 and names.index(n) > 0:
                # (Only macros of lower numbers: a cycle leaves a painted name, which no declaration answers.)
                other = r.choice(names[:names.index(n)])
                a = arity[other]
                if a is None:
                    items.append(other)
                else:
                    args = ', '.join(r.choice(params + ['1', '2', '(3 + 4)']) if params else r.choice(['1', '2', '7']) for _ in range(a))
                    items.append('%s(%s)' % (other, args) if r.random() < 0.97 else other)
            elif pick < 0.75:
                items.append(r.choice(['1', '2', '10', '0x10', '3u', '7L', '1', '2', '10', '0x10', '3u', '7L', '1', '2', '10', '0x10', '3u', '7L', '1.2.3e' if r.random() < 0.3 else '5']))
            else:
                items.append(r.choice(['x_global', 'sizeof(int)', '(long)1', 'K_ENUM', '4', '6']))
        ops = ['+', '-', '*', '|', '&', '^']
        text = items[0]
        for it in items[1:]:
            text += ' %s %s' % (r.choice(ops), it)
        # Bytes that keep the line eager, now and then.
        tweak = r.random()
        if tweak < 0.06 and params:
            text = '#' + params[0] + ' [0]' if r.random() < 0.5 else text + ' + sizeof(#' + params[0] + ')'
        elif tweak < 0.1 and len(params) >= 2:
            text = '(' + params[0] + ' ## ' + params[1] + ')'
        elif tweak < 0.14:
            text += ' /* note */'
        elif tweak < 0.17:
            text += ' + sizeof("s")'
        elif tweak < 0.2:
            text += " + 'c'"
        elif tweak < 0.23:
            text = text.replace(' + ', ' + \\\n    ', 1)
        elif tweak < 0.25:
            text += ' % 3'
        elif tweak < 0.27:
            text = '__VA_ARGS__' if r.random() < 0.5 else text
        elif tweak < 0.285:
            text = '((' + text   # unbalanced
        return '(' + text + ')'
    def define(n):
        params = ['p%d' % k for k in range(arity[n] or 0)]
        if arity[n] is None:
            head_ = n + ' '
        else:
            sep = r.choice([', ', ',', ' , '])
            head_ = '%s(%s) ' % (n, sep.join(params))
            if r.random() < 0.03:
                head_ = '%s(%s, ...) ' % (n, sep.join(params)) if params else '%s(...) ' % n
            if r.random() < 0.02 and params:
                head_ = '%s(%s, %s) ' % (n, params[0], params[0])
        return '#define ' + head_ + body(n)
    order = names[:]
    r.shuffle(order)
    for n in order:
        lines.append(define(n))
        defined[n] = True
        action = r.random()
        if action < 0.08:
            lines.append(define(n) if r.random() < 0.2 else lines[-1])   # redefined, the same or not
        elif action < 0.12:
            lines.append('#undef ' + n)
            lines.append(define(n))
        elif action < 0.15:
            lines.append('#pragma push_macro("%s")' % n)
            lines.append('#undef ' + n)
            lines.append(define(n))
            lines.append('#pragma pop_macro("%s")' % n)
    def use(n, ctx):
        a = arity[n]
        if a is None:
            return n
        k = a if r.random() < 0.97 else a + r.choice([-1, 1])
        k = max(k, 0)
        args = ', '.join(r.choice(['1', '2', 'v', '(v + 1)', names[0] if arity[names[0]] is None else '3']) for _ in range(k))
        return '%s(%s)' % (n, args)
    # The definitions in a system header (only a system header's are read lazily); the uses in the unit's file.
    header = '\n'.join(lines) + '\n'
    text = 'enum { K_ENUM = 3 };\nstatic long x_global = 5;\n#include <defs.h>\n'
    if r.random() < 0.25:
        n = r.choice(names)
        text += '#if defined(%s) && %s\n#define IF_RESULT 1\n#else\n#define IF_RESULT 2\n#endif\n' % (n, use(n, 'if').replace('v', '1').replace('x_global', '1').replace('sizeof(int)', '4').replace('(long)', '').replace('K_ENUM', '3'))
    else:
        text += '#define IF_RESULT 3\n'
    if r.random() < 0.3:
        text += '#ifdef %s\n#define HAS 1\n#else\n#define HAS 0\n#endif\n' % r.choice(names)
    else:
        text += '#define HAS 0\n'
    uses = [use(n, 'code') for n in r.sample(names, r.randint(0, len(names)))]
    expr = ' + '.join('(long)(%s)' % u for u in uses) if uses else '0'
    text += 'long run(long v)\n{\n    return v + IF_RESULT + HAS + %s;\n}\n' % expr
    return header, text

def compile_with(compiler, source, quiet, tag, mode='--tape'):
    obj = os.path.join(work, tag + '.o')
    bails = os.path.join(work, tag + '.bails')
    for path in (obj, bails):
        if os.path.exists(path):
            os.remove(path)
    env = dict(os.environ, BUSTER_TEST_TAPE_BAILS=bails)
    p = subprocess.run([compiler, '-c', mode] + (['-w'] if quiet else []) + ['-isystem', os.path.join(work, 'sys'), '-o', obj, source], env=env, capture_output=True, timeout=60)
    reason = open(bails, errors='replace').read().split('\t')[0] if os.path.exists(bails) else ''
    digest = hashlib.sha256(open(obj, 'rb').read()).hexdigest() if os.path.exists(obj) else 'none'
    return (p.returncode, reason, digest, p.stderr.decode(errors='replace').replace(tag, 'X'))

r = random.Random(seed)
written = left = differ = taken = 0
reasons = {}
for n in range(count):
    header, text = make_unit(r)
    os.makedirs(os.path.join(work, 'sys'), exist_ok=True)
    open(os.path.join(work, 'sys', 'defs.h'), 'w').write(header)
    source = os.path.join(work, 'unit.c')
    open(source, 'w').write(text)
    for quiet in (False, True):
        a = compile_with(base, source, quiet, 'base')
        b = compile_with(head, source, quiet, 'head')
        if a != b:
            ok = False
            if a[1] != '' and b[1] == '' and b[0] == 0:
                # The later tree takes a unit the earlier left: the full pipeline must be silent on it.
                full = compile_with(base, source, quiet, 'full', '--no-direct')
                ok = full[0] == 0 and full[3].strip() == ''
                taken += 1 if ok else 0
            if not ok:
                differ += 1
                keep = os.path.join(work, 'differ-%d-%d%s.c' % (seed, n, '-w' if quiet else ''))
                open(keep, 'w').write('/* defs.h:\n' + header.replace('*/', '* /') + '*/\n' + text)
                print('DIFFER %s: base %r head %r' % (os.path.basename(keep), a[:3], b[:3]))
        if not quiet:
            if a[1] == '' and a[0] == 0:
                written += 1
            else:
                left += 1
                reasons[a[1]] = reasons.get(a[1], 0) + 1
print('seed %d: %d units, %d written by the path, %d left, %d differ, %d taken that the full pipeline is silent on' % (seed, count, written, left, differ, taken))
for reason, c in sorted(reasons.items(), key=lambda x: -x[1])[:12]:
    print('  %5d  %s' % (c, reason))
