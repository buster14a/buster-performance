#!/usr/bin/env python3
# Random units dense in comments (line comments with every awkward content, block comments, strings with `//` in them,
# directives with trailing comments, CRLF lines, UTF-8, splices, a last line without a newline) compiled by two builds:
# exit status, stderr, the tape path's bail reason and the object must be the same, plain, -w and -g.
# Usage: lines_fuzz.py BASE HEAD SEED COUNT
import hashlib, os, random, subprocess, sys

base, head, seed, count = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
work = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'work-%d' % seed)
os.makedirs(work, exist_ok=True)

WORDS = ['alpha', 'beta', 'x', 'y', 'return', 'int', 'if', 'case', '42', '0x1f', '1.5e3', 'a/b', 'p/*q', 'a//b', '*/', '/*', '//',
         '///', '"quoted"', "'c'", "it's", '#define', '#if', '\\headerfile <x86intrin.h>', '\\a __a', '\\code', 'é', '→', '\t', '  ', '*',
         '/', '\\', '\\n', '@', '`', '$', '??/', '%:', '<:', '{', '}', '(', ')', ';', ',']

def comment_text(r, n):
    return ' '.join(r.choice(WORDS) for _ in range(n))

def line_comment(r):
    # A line comment's text, then what ends it: a newline mostly; sometimes a splice (the next line goes on in it).
    head = r.choice(['//', '///', '// ', '//!', '////', '//*', '// /* x', '// x */', '//"', "//'"])
    text = head + comment_text(r, r.randint(0, 12))
    roll = r.random()
    if roll < 0.03:
        return text + ' \\\n' + comment_text(r, r.randint(0, 5)) + '\n'          # a splice: the next line is the comment's
    if roll < 0.045:
        return text + '\\\r\n' + comment_text(r, r.randint(0, 5)) + '\n'
    if roll < 0.048:
        return text + '\\ \n'                                                      # backslash, space, newline: the unit leaves
    if roll < 0.12:
        return text + '\r\n'
    return text + '\n'

def block_comment(r):
    inner = comment_text(r, r.randint(0, 10))
    if r.random() < 0.3:
        inner += '\n' + comment_text(r, r.randint(0, 8))
    if r.random() < 0.1:
        inner += ' // not a line comment '
    return '/*' + inner.replace('*/', '* /') + '*/'

def filler(r):
    roll = r.random()
    if roll < 0.55:
        return line_comment(r)
    if roll < 0.75:
        return block_comment(r) + r.choice([' ', '', '\n'])
    if roll < 0.85:
        return ' ' * r.randint(0, 70)
    return '\n'

def expr(r, depth, names):
    if depth == 0 or r.random() < 0.3:
        return r.choice(names + [str(r.randint(0, 99)), '"a//b"[0]', "'/'", '"/*x*/"[1]', 'sizeof("//")'])
    op = r.choice(['+', '-', '*', '/', '%', '&', '|', '^', '<<', '>>'])
    left, right = expr(r, depth - 1, names), expr(r, depth - 1, names)
    if op in ('/', '%'):
        right = '(%s | 1)' % right
    if op in ('<<', '>>'):
        right = '(%s & 7)' % right
    sep = r.choice([' ', '', ' ' + (block_comment(r) if r.random() < 0.2 else '') + ' '])
    return '(%s%s%s%s%s)' % (left, sep, op, sep, right)

def unit(r):
    out = []
    if r.random() < 0.5:
        out.append(line_comment(r))
    out.append('#define TWICE(v) ((v) * 2) %s' % (line_comment(r) if r.random() < 0.6 else '\n'))
    out.append('#define K %d %s' % (r.randint(1, 9), line_comment(r) if r.random() < 0.6 else '\n'))
    out.append('#if 1 %s' % (line_comment(r) if r.random() < 0.5 else '\n'))
    out.append('int kept = K;\n')
    out.append('#else %s' % (line_comment(r) if r.random() < 0.5 else '\n'))
    out.append('int dropped // in a skipped group\n = 1;\n')
    out.append('#endif %s' % (line_comment(r) if r.random() < 0.5 else '\n'))
    for i in range(r.randint(1, 6)):
        out.append('unsigned f%d(unsigned a, unsigned b) %s{' % (i, filler(r) if r.random() < 0.5 else ''))
        out.append(filler(r))
        names = ['a', 'b']
        for j in range(r.randint(1, 6)):
            name = 'v%d' % j
            out.append('    unsigned %s = %s;%s' % (name, expr(r, r.randint(0, 3), names), filler(r)))
            if r.random() < 0.3:
                out.append(filler(r))
            names.append(name)
        out.append('    return TWICE(%s) + kept;%s}\n' % (expr(r, 2, names), filler(r) if r.random() < 0.5 else ''))
        if r.random() < 0.4:
            out.append(filler(r))
    text = ''.join(out)
    if r.random() < 0.15:
        text = text.rstrip('\n') + r.choice(['// last line, no newline', '/* last */', ' // x \\'])
    return text

def compile_once(compiler, src, obj, extra):
    bails = obj + '.bails'
    if os.path.exists(bails):
        os.remove(bails)
    env = dict(os.environ, BUSTER_TEST_TAPE_BAILS=bails)
    p = subprocess.run([compiler, '--tape', '-c', '-O0'] + extra + [src, '-o', obj], capture_output=True, env=env, cwd=work)
    digest = hashlib.sha256(open(obj, 'rb').read()).hexdigest() if p.returncode == 0 and os.path.exists(obj) else '-'
    bail = open(bails).read().strip() if os.path.exists(bails) else ''
    if os.path.exists(obj):
        os.remove(obj)
    return (p.returncode, p.stderr.decode('latin-1').replace(obj, 'OBJ'), digest, bail)

r = random.Random(seed)
diffs = 0
taken = 0
for k in range(count):
    src = os.path.join(work, 'u%d.c' % k)
    with open(src, 'wb') as f:
        f.write(unit(r).encode('utf-8'))
    for extra in ([], ['-w'], ['-w', '-g']):
        a = compile_once(base, src, os.path.join(work, 'a.o'), extra)
        b = compile_once(head, src, os.path.join(work, 'b.o'), extra)
        if a != b:
            diffs += 1
            print('DIFF', src, extra, a[:2], a[3], '|', b[:2], b[3])
            os.rename(src, src + '.diff')
            break
        if extra == ['-w'] and a[0] == 0 and not a[3]:
            taken += 1
    if os.path.exists(src):
        os.remove(src)
print('seed %d: %d units, %d differences, %d taken by the tape path under -w' % (seed, count, diffs, taken))
