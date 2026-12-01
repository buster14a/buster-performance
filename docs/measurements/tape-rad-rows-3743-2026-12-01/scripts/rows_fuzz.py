#!/usr/bin/env python3
# Random static tables (rows of bit-fields, integers, floating members and pointers; entries of one token and of
# operations, in any order) compiled by two builds of the compiler: the verdict (the tape path's reason for leaving, or
# none), the exit status, what was printed and the object must be the same, with and without -w.
# Usage: rows_fuzz.py BASE HEAD SEED COUNT [--clang]
# (#3743's row runs: members that are arrays and records, and a -g compile too.)
import hashlib, os, random, subprocess, sys

base, head, seed, count = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
with_clang = '--clang' in sys.argv
work = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'work-%d' % seed)
os.makedirs(work, exist_ok=True)

BIT_TYPES = [('unsigned', 32, False), ('int', 32, True), ('unsigned char', 8, False), ('signed char', 8, True), ('short', 16, True),
             ('unsigned short', 16, False), ('long', 64, True), ('unsigned long', 64, False), ('_Bool', 1, False), ('enum E', 32, False),
             ('unsigned long long', 64, False), ('char', 8, True)]
PLAIN_INT = [('char', 8, True), ('unsigned char', 8, False), ('short', 16, True), ('unsigned short', 16, False), ('int', 32, True), ('unsigned', 32, False),
             ('long', 64, True), ('unsigned long', 64, False), ('_Bool', 1, False), ('enum E', 32, False)]
FLOATS = ['float', 'double', 'long double']
POINTERS = ['const char*', 'const void*', 'const int*']

def make_enum(r):
    names = []
    text = 'enum E { '
    value = 0
    for i in range(r.randint(3, 9)):
        name = 'K%d' % i
        if r.random() < 0.5:
            value = r.choice([0, 1, 2, 3, 5, 7, 8, 15, 16, 31, 255, 256, 1000, 65535, 65536, 0x7fffffff, r.randint(0, 40)])
            text += '%s = %d, ' % (name, value)
        else:
            text += '%s, ' % name
        names.append((name, value))
        value += 1
    text += 'K_LAST };\n'
    names.append(('K_LAST', value))
    # A second enum with a negative enumerator and a big one.
    text += 'enum N { N_NEG = -3, N_ZERO, N_ONE = 1, N_BIG = 0x100000000 };\n'
    return text, names

def int_entry(r, bits, signed, enums, safe):
    high = (1 << (bits - (1 if signed else 0))) - 1 if bits < 64 else (1 << 62)
    fitting = [name for name, value in enums if 0 <= value <= high]
    choices = []
    if safe:
        choices += [lambda: str(r.randint(0, min(high, 9)))] * 4
        choices += [lambda: str(r.randint(0, min(high, 0x7fffffff)))] * 3
        if fitting:
            choices += [lambda: r.choice(fitting)] * 4
        choices += [lambda: '%du' % r.randint(0, min(high, 0xffffffff)), lambda: '0x%x' % r.randint(0, min(high, 0xffffffff)), lambda: '%dul' % r.randint(0, high),
                    lambda: '%dll' % r.randint(0, min(high, (1 << 62))), lambda: '0', lambda: "'%s'" % r.choice('abcz019') if high >= 127 else '1']
        if r.random() < 0.25:
            choices += [lambda: '(%d)' % r.randint(0, min(high, 9)), lambda: '%d + 0' % r.randint(0, min(high, 9)), lambda: '+%d' % r.randint(0, min(high, 9)),
                        lambda: (r.choice(fitting) + ' | 0') if fitting else '0', lambda: '(int)%d' % r.randint(0, min(high, 9)), lambda: '1 ? %d : 0' % r.randint(0, min(high, 9)),
                        lambda: 'sizeof(char)', lambda: '!1', lambda: '1 == 1' if high >= 1 else '0', lambda: '1 - 1', lambda: '(0)']
    elif bits == 1 and r.random() < 0.4:
        # (A one-bit field, a _Bool's among them: constants an address's truth made, which the field's width holds.)
        return r.choice(['0 && &g', '1 || &g', '(0 && &g)', '(1 || &g)', '0 && ints', '1 || words', '0', '1'])
    else:
        names = [name for name, value in enums]
        choices += [lambda: str(r.randint(0, 9)), lambda: str(r.choice([255, 256, 65535, 65536, 0x7fffffff, 127, 128, 1, 2, 3, 4, 7, 8, 15, 16, 31, 32, 63, 64])),
                    lambda: r.choice(names), lambda: r.choice(['N_NEG', 'N_ZERO', 'N_ONE', 'N_BIG']), lambda: '-1', lambda: '-%d' % r.randint(1, 300), lambda: '~0', lambda: '~0u',
                    lambda: '~%d' % r.randint(0, 9), lambda: '-(%d)' % r.randint(0, 9), lambda: '(-1)', lambda: '4294967295u', lambda: '0xffffffffu', lambda: '18446744073709551615ull',
                    lambda: '0x7fffffffffffffffll', lambda: '%d' % (high + 1), lambda: '%d' % high, lambda: '%du' % (high + 1), lambda: '1 << %d' % r.randint(0, 31),
                    lambda: '%s | %s' % (r.choice(names), r.choice(names)), lambda: '%s + 1' % r.choice(names), lambda: '(unsigned char)%d' % r.randint(0, 600), lambda: '(int)3.0',
                    lambda: '0 && &g', lambda: '1 || &g', lambda: '(0 && &g)', lambda: '&g != 0', lambda: '&g == 0', lambda: '!&g', lambda: '1.0', lambda: '2.5', lambda: '1e3', lambda: '0.0', lambda: '1.5f',
                    lambda: '2.0L', lambda: "'a'", lambda: 'sizeof(int)', lambda: 'sizeof(long) * 100', lambda: '!0', lambda: '1 == 1', lambda: '3 > 2', lambda: '1 ? 2 : 3',
                    lambda: '1 ? 300 : 3', lambda: '(char)1', lambda: '(_Bool)5', lambda: '5 / 2', lambda: '5 %% 3' % (), lambda: '0', lambda: '1', lambda: '(1, 2)', lambda: '1 - 1', lambda: '-0',
                    lambda: '0x100000000', lambda: '0ll', lambda: '1ull', lambda: '-1ll', lambda: '-1u', lambda: '__LINE__', lambda: '"s"[0]']
    return r.choice(choices)()

def float_entry(r, safe):
    if safe:
        return r.choice(['1.5', '2', '1e3', '1.5f', '2.0L', '0', '0.0', '3', 'K0', '100', '0.25', '1.0e-3', '7u', '9l'])
    return r.choice(['1.5', '-1.5', '-2', '16777217', '9007199254740993', '1 + 1', '1.0 / 3', 'K_LAST', 'N_NEG', 'N_BIG', '(float)1', '1e400', '1e-400', '0x1p3', '1.0e40f', '1.0e40',
                     '18446744073709551615ull', '4294967295u', '-0.0', '3', '.5', '5.', '2.0L', '1.0e4000L', '!0', '1 ? 2.0 : 3'])

def pointer_entry(r, kind, safe):
    if kind == 'const char*':
        good = ['0', '"text"', 'words', '(void*)0', '""', '(const char*)0']
    elif kind == 'const void*':
        good = ['0', '(void*)0', '&g', 'ints', '"v"', 'words']
    else:
        good = ['0', '&g', 'ints', '(void*)0', '&ints[1]', 'ints + 1']
    if safe:
        return r.choice(good)
    return r.choice(good + ['1 - 1', '(0)', '0L', '0u', '(1 - 1)', '-0', '!1', '0 * 5', 'K0 * 0', '0x0', "'\\0'", '(int)0', '0ll', '0 && &g', '+0', '((0))', 'N_ZERO', '5', '&g + 1' if kind != 'const void*' else '&g'])

def make_unit(r):
    enum_text, enums = make_enum(r)
    safe_unit = r.random() < 0.45
    text = enum_text + 'static int g;\nstatic const int ints[4] = { 1, 2, 3, 4 };\nstatic const char words[] = "words";\n'
    reads = []
    for s in range(r.randint(1, 3)):
        fields = []
        for i in range(r.randint(1, 10)):
            pick = r.random()
            if pick < 0.6:
                ctype, bits, signed = r.choice(BIT_TYPES)
                width = 1 if ctype == '_Bool' else r.randint(1, bits)
                if r.random() < 0.5:
                    width = min(width, r.randint(1, 8))
                fields.append(('bit', ctype, width, signed))
            elif pick < 0.8:
                ctype, bits, signed = r.choice(PLAIN_INT)
                fields.append(('int', ctype, bits, signed))
            elif pick < 0.85:
                fields.append(('float', r.choice(FLOATS), 0, False))
            elif pick < 0.9:
                fields.append(('pointer', r.choice(POINTERS), 0, False))
            elif pick < 0.95:
                fields.append(('array', 'unsigned char', 2, False))
            else:
                fields.append(('nested', 'struct In', 0, False))
        packed = '__attribute__((packed)) ' if r.random() < 0.1 else ''
        if s == 0:
            text += 'struct In { unsigned a : 3; enum E b : 4; int c; };\n'
        text += 'struct %sS%d {' % (packed, s)
        for i, f in enumerate(fields):
            if f[0] == 'array':
                text += ' unsigned char f%d[2];' % i
            elif f[0] == 'nested':
                text += ' struct In f%d;' % i
            elif f[0] == 'bit':
                text += ' %s f%d : %d;' % (f[1], i, f[2])
            elif f[0] == 'pointer':
                text += ' %s f%d;' % (f[1], i)
            else:
                text += ' %s f%d;' % (f[1], i)
        text += ' };\n'

        def entry(f, safe):
            if f[0] == 'array':
                a, b = int_entry(r, 8, False, enums, safe), int_entry(r, 8, False, enums, safe)
                return '{ %s, %s }' % (a, b) if r.random() < 0.7 else '%s, %s' % (a, b)
            if f[0] == 'nested':
                a, b, c = int_entry(r, 3, False, enums, safe), int_entry(r, 4, False, enums, safe), int_entry(r, 32, True, enums, safe)
                return '{ %s, %s, %s }' % (a, b, c) if r.random() < 0.7 else '%s, %s, %s' % (a, b, c)
            if f[0] == 'bit':
                return int_entry(r, f[2], f[3] or f[1] == 'int', enums, safe)
            if f[0] == 'int':
                return int_entry(r, f[2], f[3], enums, safe)
            if f[0] == 'float':
                return float_entry(r, safe)
            return pointer_entry(r, f[1], safe)

        def row(braces):
            safe = safe_unit or r.random() < 0.8
            used = fields if r.random() < 0.7 else fields[:r.randint(1, len(fields))]
            items = []
            for i, f in enumerate(used):
                value = entry(f, safe)
                if braces and r.random() < 0.05:
                    items.append('.f%d = %s' % (i, value))
                elif braces and r.random() < 0.03:
                    items.append('{ %s }' % value)
                else:
                    items.append(value)
            inner = ', '.join(items) + (',' if r.random() < 0.15 else '')
            return '{ %s }' % inner if braces else ', '.join(items)

        rows = r.randint(1, 6)
        shape = r.random()
        where = r.random()
        if shape < 0.75:
            table = 'static const struct S%d t%d[] = { %s%s };' % (s, s, ', '.join(row(True) for _ in range(rows)), ',' if r.random() < 0.3 else '')
        elif shape < 0.9:
            # Flat: every row whole, so that the rows stay aligned.
            flat = []
            for _ in range(rows):
                safe = safe_unit or r.random() < 0.8
                flat += [entry(f, safe) for f in fields]
            table = 'static struct S%d t%d[%d] = { %s };' % (s, s, rows, ', '.join(flat))
        else:
            table = 'static struct S%d t%d[1] = { %s };' % (s, s, row(True))
        if where < 0.8:
            text += table + '\n'
            reads.append('t%d[0].f0' % s)
        elif where < 0.99:
            text += 'static long in%d(long v)\n{\n    %s\n    return v + (long)t%d[0].f0;\n}\n' % (s, table, s)
            reads.append('in%d(v)' % s)
        else:
            text += 'static long in%d(long v)\n{\n    return v + ({ %s (long)t%d[0].f0; });\n}\n' % (s, table, s)
            reads.append('in%d(v)' % s)
        # Scalars declared together: each but the last ends at a comma.
        if r.random() < 0.5:
            safe = safe_unit or r.random() < 0.7
            kind = r.choice(['int', 'unsigned char', 'long', '_Bool', 'const char*', 'double', 'short'])
            if kind == 'const char*':
                text += 'static const char *p%da = %s, *p%db = %s, *p%dc = %s;\n' % (s, pointer_entry(r, kind, safe), s, pointer_entry(r, kind, safe), s, pointer_entry(r, kind, safe))
            elif kind == 'double':
                text += 'static double d%da = %s, d%db = %s;\n' % (s, float_entry(r, safe), s, float_entry(r, safe))
            else:
                bits = {'int': 32, 'unsigned char': 8, 'long': 64, '_Bool': 1, 'short': 16}[kind]
                signed = kind in ('int', 'long', 'short')
                text += 'static %s v%da = %s, v%db = %s, v%dc = %s;\n' % (kind, s, int_entry(r, bits, signed, enums, safe), s, int_entry(r, bits, signed, enums, safe), s, int_entry(r, bits, signed, enums, safe))
    text += 'long run(long v)\n{\n    return v + g + ints[0] + words[0]'
    for read in reads:
        text += ' + (long)%s' % read
    text += ';\n}\n'
    return text

def compile_with(compiler, source, quiet, tag):
    obj = os.path.join(work, tag + '.o')
    bails = os.path.join(work, tag + '.bails')
    for path in (obj, bails):
        if os.path.exists(path):
            os.remove(path)
    env = dict(os.environ, BUSTER_TEST_TAPE_BAILS=bails)
    flags = ['-g'] if quiet == 'g' else (['-w'] if quiet else [])
    p = subprocess.run([compiler, '-c', '--tape'] + flags + ['-o', obj, source], env=env, capture_output=True, timeout=60)
    reason = ''
    if os.path.exists(bails):
        reason = open(bails, errors='replace').read().split('\t')[0]
    digest = hashlib.sha256(open(obj, 'rb').read()).hexdigest() if os.path.exists(obj) else 'none'
    return (p.returncode, reason, digest, p.stderr.decode(errors='replace').replace(tag, 'X'))

r = random.Random(seed)
written = left = differ = clang_warned = 0
reasons = {}
for n in range(count):
    text = make_unit(r)
    source = os.path.join(work, 'unit.c')
    open(source, 'w').write(text)
    for quiet in (False, True, 'g'):
        a = compile_with(base, source, quiet, 'base')
        b = compile_with(head, source, quiet, 'head')
        if a != b:
            differ += 1
            keep = os.path.join(work, 'differ-%d-%d%s.c' % (seed, n, '-g' if quiet == 'g' else '-w' if quiet else ''))
            open(keep, 'w').write(text)
            print('DIFFER %s: base %r head %r' % (keep, a[:3], b[:3]))
        if quiet is False:
            if a[1] == '' and a[0] == 0:
                written += 1
                if with_clang:
                    # (The full pipeline is the judge of what the path must leave: what it prints.)
                    c = subprocess.run([base, '-c', '--no-direct', '-o', os.path.join(work, 'full.o'), source], capture_output=True)
                    if b'warning' in c.stderr or b'error' in c.stderr:
                        clang_warned += 1
                        keep = os.path.join(work, 'full-%d-%d.c' % (seed, n))
                        open(keep, 'w').write(text)
            else:
                left += 1
                reasons[a[1]] = reasons.get(a[1], 0) + 1
print('seed %d: %d units, %d written by the path, %d left, %d differ%s' % (seed, count, written, left, differ, (', %d written though the full pipeline prints' % clang_warned) if with_clang else ''))
for reason, c in sorted(reasons.items(), key=lambda x: -x[1])[:25]:
    print('  %5d  %s' % (c, reason))
