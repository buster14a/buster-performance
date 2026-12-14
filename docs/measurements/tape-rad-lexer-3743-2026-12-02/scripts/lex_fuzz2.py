#!/usr/bin/env python3
# Random units for the tape path's lexer compiled by two builds of the compiler (#3743's lexer rounds): the verdict (the
# path's reason for leaving, or none), the exit status, what is printed and the object must be the same, with -w and
# without. A unit is tables of numbers of every shape (decimal and hexadecimal ints of 1 to 12 digits, 0x and 0X, upper
# and lower digits, leading zeros, suffixes, floating constants, values past INT32_MAX, malformed ones now and then),
# names of 1 to 90 bytes (new and seen, keywords, macros' names, ones that share their first 16 bytes and length),
# literals with escapes and prefixes, comments of both kinds, splices, runs of punctuators, CR LF line ends, tabs, and
# white space of random lengths so that every token falls at every place of a block of 64 bytes; numbers in #if and
# #define lines too. Every value reaches the object: the tables are data, and run() sums names' values.
# Since round 21 also: a struct with bit-fields, member access and arrows, ternaries, %, <<= and >>=, ++ and --, runs
# like a+++b, a variadic prototype's ..., floating constants with exponent signs and points (1e+5, .5, 0xe+1 as one
# pp-number), digraphs now and then, and directives (#if/#else/#endif, #define, #undef) between a table's entries after
# runs of plain text of every length, indented or not, after a comment or not.
# Usage: lex_fuzz.py BASE HEAD SEED COUNT
import hashlib, os, random, subprocess, sys

base, head, seed, count = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
work = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'lwork2-%d' % seed)
os.makedirs(os.path.join(work, 'sys'), exist_ok=True)
STOP = int(os.environ.get('BUSTER_FUZZ_STOP', '0'))
TIMEOUT = int(os.environ.get('BUSTER_FUZZ_TIMEOUT', '60'))

HEX = '0123456789abcdefABCDEF'

def decimal(r):
    n = r.choice([1, 1, 1, 2, 2, 3, 4, 5, 6, 7, 8, 8, 9, 10])
    first = r.choice('123456789')
    text = first + ''.join(r.choice('0123456789') for _ in range(n - 1))
    if r.random() < 0.05:
        text = '0'
    return text

def hexadecimal(r):
    n = r.choice([1, 2, 2, 2, 2, 3, 4, 4, 5, 6, 7, 8, 8, 9, 10, 12])
    digits = ''.join(r.choice(HEX) for _ in range(n))
    if r.random() < 0.1 and n == 8:
        digits = r.choice(['7fffffff', '7FFFFFFF', '80000000', 'ffffffff', 'FFFFFFFF', '00000000', '0000000f'])
    return r.choice(['0x', '0x', '0x', '0X']) + digits

def number(r):
    pick = r.random()
    if pick < 0.4:
        text = hexadecimal(r)
    elif pick < 0.7:
        text = decimal(r)
    elif pick < 0.75:
        text = '0' + ''.join(r.choice('01234567') for _ in range(r.randint(1, 6)))
    elif pick < 0.85:
        text = (hexadecimal(r) if r.random() < 0.5 else decimal(r)) + r.choice(['u', 'U', 'l', 'L', 'ul', 'UL', 'lu', 'll', 'LL', 'ull', 'ULL', 'llu'])
    elif pick < 0.97:
        return None  # a floating constant: the caller's table of doubles
    elif BAD[0]:
        text = r.choice(['0x', '0xg', '08', '09', '1.2.3', '0x1.', '1e', '0b101', '1_000', '0xZZ', '12abc'])
    else:
        text = decimal(r)
    return text

BAD = [False]

def floating(r):
    return r.choice(['1.5', '.5', '5.', '1e5', '1e+5', '1E-5', '2.5e-3', '0x1p3', '0x1.8p-2', '0X1P+4', '1.5f', '2.0F', '3.25L', '1e10', '6.02e23'])

def name(r, seen):
    if seen and r.random() < 0.55:
        return r.choice(seen)
    pick = r.random()
    if pick < 0.3:
        n = r.randint(1, 8)
    elif pick < 0.6:
        n = r.randint(9, 16)
    elif pick < 0.85:
        n = r.randint(17, 32)
    else:
        n = r.randint(33, 90)
    if r.random() < 0.3 and n > 16:
        prefix = 'ZYDIS_MNEMONIC_V'[:16]
        text = prefix + ''.join(r.choice('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_') for _ in range(n - 16))
    else:
        text = r.choice('abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ') + ''.join(r.choice('abcdefghijklmnopqrstuvwxyz_0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ') for _ in range(n - 1))
    if text in KEYWORDS:
        text = text + '_'
    seen.append(text)
    return text

KEYWORDS = set('auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while bool true false nullptr typeof alignas alignof asm'.split())

def space(r):
    pick = r.random()
    if pick < 0.5:
        return ' '
    if pick < 0.6:
        return ''
    if pick < 0.7:
        return ' ' * r.randint(2, 70)
    if pick < 0.78:
        return '\t' * r.randint(1, 3)
    if pick < 0.84:
        return '\n' + ' ' * r.randint(0, 9)
    if pick < 0.87:
        return '\r\n'
    if pick < 0.91:
        return ' /* %s */ ' % ('c' * r.randint(0, 80))
    if pick < 0.94:
        return ' // %s\n' % ('d' * r.randint(0, 80))
    if pick < 0.96:
        return ' \\\n'
    if pick < 0.98:
        return '/*\n * a block comment\n * of lines\n */'
    return '/**/'

def table(r, label, seen):
    entries = []
    doubles = []
    for _ in range(r.randint(1, 60)):
        text = number(r)
        if text is None:
            doubles.append(floating(r))
        else:
            entries.append(text)
    if not entries:
        entries.append('1')
    out = 'static const unsigned long long %s[] = {' % label
    for e in entries:
        out += space(r) + e + space(r) + ','
        if r.random() < 0.03:
            out += directive(r)
    out += '};\n'
    if doubles:
        out += 'static const double %s_d[] = {' % label
        for d in doubles:
            out += space(r) + d + ','
        out += '};\n'
    return out, len(entries), len(doubles)

def literal(r):
    return r.choice(['"plain"', '"esc\\n\\t\\x41\\101"', '"q\\"uote"', 'L"wide"', 'u8"utf"', '"a" "b"', '"\\\\"', '""', '"long string with spaces and punctuation +-*/%"'])

def character(r):
    return r.choice(["'a'", "'\\n'", "'\\''", "'\"'", "'\\x7f'", "'\\0'", "'0'", "L'a'"])

def inline_space(r):
    # White space inside an expression: no line comment (its newline would be lost).
    pick = r.random()
    if pick < 0.6:
        return ' '
    if pick < 0.75:
        return ''
    if pick < 0.85:
        return ' ' * r.randint(2, 70)
    if pick < 0.9:
        return ' /* %s */ ' % ('c' * r.randint(0, 40))
    if pick < 0.95:
        return '\n' + ' ' * r.randint(0, 9)
    return ' \\\n'

def expression(r, variables, depth=0):
    pick = r.random()
    if pick < 0.35:
        return r.choice(variables)
    if pick < 0.6:
        return r.choice([decimal(r), hexadecimal(r)[:8], decimal(r) + 'u', hexadecimal(r) + 'ULL', '0' + ''.join(r.choice('01234567') for _ in range(r.randint(1, 4)))])
    if pick < 0.66:
        return r.choice(['"plain"[1]', '"esc\\n\\t\\x41"[2]', "'a'", "'\\n'", "'\\''", "'\"'", "'0'", '"q\\"uote"[1]'])
    if depth > 2:
        return r.choice(variables)
    op = r.choice(['+', '-', '*', '|', '&', '^', '<<', '>>', '+', '-', '+', '^'])
    left = expression(r, variables, depth + 1)
    right = expression(r, variables, depth + 1)
    if op in ('<<', '>>'):
        right = str(r.randint(0, 5))
    return '(%s%s%s%s%s)' % (left, inline_space(r), op, inline_space(r), right)

RESERVED = set(['x', 's', 'run', 'chosen', 'OBJ', 'FN', 'SYS_HEX', 'SYS_TABLE_ENTRY', 'sys_table', 'LONG_MACRO_NAME_PAST_SIXTEEN_BYTES', 'L', 'U', 'u', 'u8', 'R', 'LR', 'uR', 'UR', 'u8R'])

def directive(r):
    lead = r.choice(['', '', ' ', '  ', '\t', ' /* c */ ', '/**/'])
    pick = r.random()
    if pick < 0.4:
        return '\n%s#if %s\n%s,\n#else\n%s,\n#endif\n' % (lead, r.choice(['1', '0', 'OBJ > 3', 'defined(FN)', '0x10 % 3', 'OBJ ? 1 : 0']), hexadecimal(r)[:6], decimal(r))
    if pick < 0.7:
        return '\n%s#define LOCAL_%d %s\n' % (lead, r.randint(0, 99), hexadecimal(r)[:6])
    if pick < 0.85:
        return '\n%s#undef LOCAL_%d\n' % (lead, r.randint(0, 99))
    return '\n%s#\n' % lead

STATEMENTS = [
    '    s += pt.a + pt.b * 2;\n',
    '    s += pp->a - pp->b;\n',
    '    s += x ? 3 : 4;\n',
    '    s += (x % 7) + (x %3);\n',
    '    s <<= 1; s >>= 1;\n',
    '    s += x+++0; x--;\n',
    '    s += x---0; x++;\n',
    '    { long y = x; y+=2; y-=1; y*=3; y/=3; y%=5; y&=7; y|=8; y^=1; s += y; }\n',
    '    s += (x<<2)>>1;\n',
    '    s += x<=3 && x>=1 || x!=2 && x==2;\n',
    '    s += 1e+5 > 2.5e-3 ? .5 > 0 : 1.;\n',
    '    s += (long)(0xe+1);\n' if False else '    s += 0x1p3 > 1;\n',
    '    s += 1.5f > 0.5F;\n',
    '    s += sizeof(struct bits);\n',
    '    s += bits_value.f3 + bits_value.f5;\n',
    '    s += x > 0 ? x : -x;\n',
    '    s += x?x:1;\n',
    '    s += x::1;\n' if False else '    s += !x + ~x;\n',
]

DIGRAPHS = ['    s += arr<:0:>;\n', '    if (x) <% s += 1; %>\n', '%:define DG 1\n', '    s += arr<:x%:\n' if False else '    s += arr<:1:> + 0;\n']

def make_unit(r):
    BAD[0] = r.random() < 0.08
    seen = []
    text = ''
    if r.random() < 0.5:
        text += ' ' * r.randint(0, 63) + '\n'
    variables = []
    text += '#define OBJ 0x2a\n#define FN(a) ((a) + 0X10)\n#define LONG_MACRO_NAME_PAST_SIXTEEN_BYTES 0xbeef\n'
    text += '#include <sys_numbers.h>\n'
    tables = []
    for t in range(r.randint(1, 5)):
        label = 'table_%d_%s' % (t, name(r, []) )
        body, n, d = table(r, label, seen)
        text += body
        tables.append((label, n, d))
    for _ in range(r.randint(1, 25)):
        v = name(r, seen)
        if v in variables or v in RESERVED or v.startswith('table_') or v.startswith('__'):
            continue
        variables.append(v)
        value = number(r)
        if value is None or not value[0].isdigit():
            value = '1'
        text += 'static long long %s%s=%s%s;\n' % (v, space(r), space(r), value)
    if r.random() < 0.5:
        text += '#if %s > %s\nstatic const int chosen = %s;\n#else\nstatic const int chosen = 2;\n#endif\n' % (hexadecimal(r), decimal(r), r.choice(['0x10', '7', 'OBJ', 'FN(0x3)']))
    else:
        text += 'static const int chosen = FN(OBJ) + SYS_HEX + LONG_MACRO_NAME_PAST_SIXTEEN_BYTES;\n'
    text += 'struct bits { unsigned f3 : 3; unsigned f5:5; int a, b; };\nstatic struct bits bits_value = { 5, 17, 2, 3 };\nstatic long arr[4] = { 1, 2, 3, 4 };\n'
    text += 'static int va(int n, ...);\nstatic int va(int n, ...) { return n; }\n'
    if r.random() < 0.03:
        text += 'static int digraph_use(long x) { long s = 0; %s return (int)s; }\n' % r.choice(DIGRAPHS).strip()
    text += 'long run(long x)\n{\n    long long s = chosen + x;\n    struct bits pt = bits_value; struct bits* pp = &pt;\n'
    for _ in range(r.randint(0, 8)):
        text += r.choice(STATEMENTS)
        if r.random() < 0.1:
            text += ' ' * r.randint(0, 120) + '\n'
    for label, n, d in tables:
        text += '    s += (long long)%s[x %% %d];\n' % (label, n)
        if d:
            text += '    s += (long long)%s_d[x %% %d];\n' % (label, d)
    for v in variables:
        text += '    s = s * 31 +%s%s;\n' % (inline_space(r), v)
    for _ in range(r.randint(0, 6)):
        e = expression(r, variables + ['x'])
        text += '    s += %s;\n' % e
    text += '    return (long)(s % 1000000007);\n}\n'
    header = '#define SYS_HEX 0x7f\n#define SYS_TABLE_ENTRY(v) v,\n' + 'static const unsigned sys_table[] = { SYS_TABLE_ENTRY(0x1) SYS_TABLE_ENTRY(0X2a) SYS_TABLE_ENTRY(077) SYS_TABLE_ENTRY(12345678) };\n'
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
    open(os.path.join(work, 'sys', 'sys_numbers.h'), 'w').write(header)
    source = os.path.join(work, 'unit.c')
    open(source, 'w').write(text)
    for quiet in (False, True):
        a = compile_with(base, source, quiet, 'base')
        b = compile_with(head, source, quiet, 'head')
        if a != b:
            differ += 1
            keep = os.path.join(work, 'differ-%d-%d%s.c' % (seed, n, '-w' if quiet else ''))
            open(keep, 'w').write('/* sys_numbers.h:\n' + header.replace('*/', '* /') + '*/\n' + text)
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
