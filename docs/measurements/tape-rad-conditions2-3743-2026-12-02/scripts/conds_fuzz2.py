#!/usr/bin/env python3
# Random #if and #elif lines compiled by two builds of the compiler (#3743's conditions read straight from the line):
# the verdict (the tape path's reason for leaving, or none), the exit status, what is printed and the object must be
# the same, with -w and without. The lines are terms joined by || and &&: names (macros of one integer, of none, of
# several tokens, function-like, lazy ones in a system header, keywords, `true`), integers (decimal, hex, octal,
# suffixes, too big, malformed), `defined NAME` and `defined (NAME)`, `!` before them, comparisons after them; and near
# misses: other operators, parentheses, comments, splices, a `defined` alone, trailing tokens. Each condition picks
# which of two values a variable gets, and the unit returns their sum.
# conds_fuzz2: also parentheses around terms and groups, the arithmetic, bitwise and shift operators, ?:, unary - + ~,
# comments and splices between tokens, a splice inside a name, and lines ending in a carriage return.
# Usage: conds_fuzz2.py BASE HEAD SEED COUNT
import hashlib, os, random, subprocess, sys

base, head, seed, count = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
work = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'cwork2-%d' % seed)
os.makedirs(os.path.join(work, 'sys'), exist_ok=True)
STOP = int(os.environ.get('BUSTER_FUZZ_STOP', '0'))
TIMEOUT = int(os.environ.get('BUSTER_FUZZ_TIMEOUT', '60'))

MACROS = [
    ('ONE', '1'), ('ZERO', '0'), ('BIG', '199901L'), ('HEX', '0x1F'), ('OCT', '017'), ('UNS', '7u'), ('LL', '5LL'),
    ('EMPTY', ''), ('PAREN', '(2)'), ('SUM', '1 + 1'), ('ALIAS', 'ONE'), ('NEG', '-1'), ('HUGE', '18446744073709551615u'),
    ('CHR', "'a'"), ('FLT', '1.5'), ('STR', '"s"'),
]
FUNCS = [('F', '(x) x'), ('G', '() 1')]

def name(r):
    pick = r.random()
    if pick < 0.55:
        return r.choice(['ONE', 'ZERO', 'BIG', 'HEX', 'OCT', 'UNS', 'LL', 'PAREN', 'SUM', 'ALIAS', 'NEG', 'SYS_ONE', 'SYS_ZERO', 'SYS_BIG', 'SYS_SUM'])
    if pick < 0.6:
        return r.choice(['EMPTY', 'HUGE', 'CHR', 'FLT', 'STR'])
    if pick < 0.75:
        return r.choice(['UNDEFINED', 'nothing_here', '_X', 'x1'])
    if pick < 0.82:
        return r.choice(['F', 'G'])
    if pick < 0.88:
        return r.choice(['true', 'false', 'int', 'sizeof'])
    return r.choice(['__LINE__', '__STDC__', '__STDC_VERSION__', '__GNUC__', '__x86_64__'])

def number(r):
    if r.random() < 0.9:
        return r.choice(['0', '1', '2', '10', '0x10', '0X1f', '017', '1u', '1U', '2l', '3L', '4ll', '5LL', '6ul', '7LU', '8uLL',
                         '9223372036854775807', '0x7fffffffffffffff', '00'])
    return r.choice(['08', '9lL', '0x', '99999999999999999999', '9223372036854775808', '1e3', '1.0', '0b1', "1'0", '1lu1'])

def term(r):
    pick = r.random()
    lead = '!' * r.choice([0, 0, 0, 1, 1, 2]) + r.choice(['', '', ' '])
    if pick < 0.35:
        t = r.choice(['defined %s', 'defined(%s)', 'defined ( %s )', 'defined\t%s']) % name(r)
    elif pick < 0.65:
        t = name(r)
    elif pick < 0.85:
        t = number(r)
    elif pick < 0.87:
        t = 'defined'
    elif pick < 0.93:
        t = '(%s)' % name(r)
    else:
        t = '%s(1)' % r.choice(['F', 'F', 'F', 'G', 'UNDEFINED'])
    if r.random() < 0.35:
        op = r.choice(['==', '!=', '<=', '>=', '<', '>', '==', '>=', '<<', '>>', '+', '-', '*', '/', '%', '&', '|', '^'] + (['='] if r.random() < 0.1 else []))
        t += r.choice(['', ' ']) + op + r.choice(['', ' ']) + (number(r) if r.random() < 0.7 else name(r))
    if r.random() < 0.08:
        t = '(%s ? %s : %s)' % (t, number(r), name(r))
    if r.random() < 0.1:
        t = r.choice(['-', '+', '~', '- ']) + t
    if r.random() < 0.2:
        t = '(' + t + ')'
    return lead + t

def condition(r):
    parts = [term(r)]
    for _ in range(r.choice([0, 0, 1, 1, 2, 3])):
        parts.append(r.choice(['||', '&&', ' || ', ' && ', '|', '&']))
        parts.append(term(r))
    text = ' '.join(parts) if r.random() < 0.7 else ''.join(parts)
    if r.random() < 0.15 and len(parts) > 2:
        text = '(' + ' '.join(parts[:3]) + ') ' + ' '.join(parts[3:])
    if r.random() < 0.08:
        text = text.replace(' ', ' /* m */ ', 1)
    if r.random() < 0.05:
        text = text.replace(' ', '/*a\nb*/', 1)
    if r.random() < 0.03:
        text = text.replace('defined', 'defi\\\nned', 1)
    pick = r.random()
    if pick < 0.05:
        text += ' /* c */'
    elif pick < 0.08:
        text += ' // c'
    elif pick < 0.11:
        text = text.replace(' ', ' \\\n ', 1)
    elif pick < 0.12:
        text += ' x'
    elif pick < 0.13:
        text = ''
    return text

def make_unit(r):
    header = '#define SYS_ONE 1 /* one */\n#define SYS_ZERO 0\n#define SYS_BIG 0x7fffffffL\n#define SYS_SUM (1 + 2)\n'
    text = '#include <defs.h>\n'
    for m, body in MACROS:
        if r.random() < 0.8:
            text += '#define %s %s\n' % (m, body)
    for f, body in FUNCS:
        text += '#define %s%s\n' % (f, body)
    if r.random() < 0.3:
        # the conditions in the system header, where its macros are lazy
        header += '#if %s\n#define SYS_PICK 1\n#elif %s\n#define SYS_PICK 2\n#else\n#define SYS_PICK 3\n#endif\n' % (condition(r), condition(r))
        text += 'long sys_pick = SYS_PICK;\n'
    vars = []
    for i in range(r.randint(1, 4)):
        text += '#if %s\nlong v%d = %d;\n' % (condition(r), i, i + 1)
        for j in range(r.choice([0, 0, 1, 2])):
            text += '#elif %s\nlong v%d = %d;\n' % (condition(r), i, 100 * (j + 1) + i)
        text += '#else\nlong v%d = %d;\n#endif\n' % (i, 1000 + i)
        vars.append('v%d' % i)
    text += 'long run(void)\n{\n    return 0%s;\n}\n' % ''.join(' + ' + v for v in vars)
    if r.random() < 0.2:
        text = text.replace('\n', '\r\n')
    if r.random() < 0.1:
        header = header.replace('\n', '\r\n')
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

r = random.Random(seed)
written = left = differ = 0
reasons = {}
for n in range(count):
    if STOP and differ >= STOP:
        count = n
        break
    header, text = make_unit(r)
    open(os.path.join(work, 'sys', 'defs.h'), 'w', newline='').write(header)
    source = os.path.join(work, 'unit.c')
    open(source, 'w', newline='').write(text)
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
        if not quiet:
            if a[1] == '' and a[0] == 0:
                written += 1
            else:
                left += 1
                key = a[1] if a[1] else 'status %d' % a[0]
                reasons[key] = reasons.get(key, 0) + 1
print('seed %d: %d units, %d written by the path, %d left or failed, %d differ' % (seed, count, written, left, differ))
for key, value in sorted(reasons.items(), key=lambda kv: -kv[1])[:10]:
    print('   %5d %s' % (value, key[:150]))
