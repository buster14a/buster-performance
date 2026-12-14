#!/usr/bin/env python3
# Random units of line comments and slashes for the tape path's lexer, compiled by two builds of the compiler (#3743's
# round 25: line comments in the plain loop). The verdict (the path's reason for leaving, or none), the exit status,
# what is printed and the object must be the same, with -w and without. Comments hold every event the plain loop masks
# (quotes, #, backslashes, @, backticks, bytes past ASCII, trigraph-like ??/), *, /, */, /*, //, ///; some end in a
# splice (with white space before the newline or not), in CR LF, or at the text's end with no newline (the unit's and
# the header's); `//` comes right after tokens, inside expressions, after directives, at the text's start; division
# and /= in every spacing, `*//`, `/ *p`, `x/**/y`. White space of random lengths puts every byte at every place of a
# block of 64. Every value reaches the object: run() sums them.
# Usage: comment_fuzz.py BASE HEAD SEED COUNT
import hashlib, os, random, subprocess, sys

base, head, seed, count = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
work = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'cwork-%d' % seed)
os.makedirs(os.path.join(work, 'sys'), exist_ok=True)
STOP = int(os.environ.get('BUSTER_FUZZ_STOP', '0'))
TIMEOUT = int(os.environ.get('BUSTER_FUZZ_TIMEOUT', '60'))

WORDS = ['rjf', 'note', 'the', 'value', 'TODO', 'x', 'y_1', 'size', 'Zydis', 'table', 'a', 'b', 'NULL', 'struct', 'for', 'if']
PIECES = [' ', ' ', ' ', '  ', '\t', "'", '"', "don't", '"quoted"', '#', '#include <x.h>', '\\', '\\n', '@', '`', '$',
          '?', '??/', '??=', 'é', '—', '→', '\U0001F600', '*', '/', '*/', '/*', '//', '///', '/ /', '* /',
          '-', '=', '==', '<:', ':>', '%:', '<%', '0x1F', '1.5e+3', '.5', '...', '->', '<<=', '\x0c', '\x0b', '\x7f', '{',
          '}', ';', ',', 'R"(raw)"', "u8'a'"]

def comment_text(r):
    out = ''
    for _ in range(r.randint(0, 14)):
        if r.random() < 0.55:
            out += r.choice(WORDS)
        else:
            out += r.choice(PIECES)
        if r.random() < 0.5:
            out += ' '
    if r.random() < 0.2:
        out += r.choice(['x', 'y']) * r.randint(1, 120)
    if out.rstrip(' \t\x0b\x0c').endswith('\\'):
        out += 'z'  # (a backslash before the newline is a splice: the cases below make those)
    return out

def line_comment(r):
    # A whole line comment, its newline included (or a splice and the line it eats, or CR LF).
    lead = r.choice(['//', '//', '//', '///', '//-', '//- rjf: ', '////////////////////////////////', '//' + '/' * r.randint(0, 70), '// ', '//*', '//\\\n'])
    body = comment_text(r)
    pick = r.random()
    if pick < 0.06:
        # A splice: the next line is the comment's too.
        return lead + body + '\\\n' + comment_text(r) + ' ' + r.choice(WORDS) + '\n'
    if pick < 0.062:
        # A backslash with white space before its newline (a splice too, with a warning).
        return lead + body + '\\' + r.choice([' ', '  ', '\t', ' \t ']) + '\n' + comment_text(r) + '\n'
    if pick < 0.12:
        return lead + body + '\r\n'
    if pick < 0.14:
        return lead + body + '\\'+ '\r\n' + comment_text(r) + '\n'
    return lead + body + '\n'

def space(r):
    pick = r.random()
    if pick < 0.30:
        return ' '
    if pick < 0.40:
        return ''
    if pick < 0.50:
        return ' ' * r.randint(2, 70)
    if pick < 0.55:
        return '\t' * r.randint(1, 3)
    if pick < 0.62:
        return '\n' + ' ' * r.randint(0, 9)
    if pick < 0.92:
        return r.choice(['', ' ', '  ', '\t']) + line_comment(r) + ' ' * r.randint(0, 12)
    if pick < 0.95:
        return ' /* %s */ ' % comment_text(r).replace('*/', '* /')
    if pick < 0.97:
        return ' \\\n'
    return '/**/'

def name(r):
    return r.choice(['va', 'vb', 'vc', 'vd', 'value_with_a_long_name', 'x', 's'])

def operand(r, depth):
    pick = r.random()
    if pick < 0.4 or depth > 2:
        return r.choice(['va', 'vb', 'vc', 'vd', 'x', 'value_with_a_long_name', '7', '0x1f', '13u', '(*pv)', 'arr[1]', 'pt.f'])
    return expression(r, depth + 1)

def expression(r, depth=0):
    op = r.choice(['/', '/', '/', '+', '-', '*', '%', '^', '|', '&'])
    left = operand(r, depth)
    if op in ('/', '%'):
        right = r.choice(['3', '7', '0x10', '5u', '(*pv | 1)', '(va | 1)', '2'])
    else:
        right = operand(r, depth)
    gap1 = r.choice([' ', '', '  ', '\t']) if r.random() < 0.85 else space(r)
    gap2 = r.choice([' ', '', '  ', '\t']) if r.random() < 0.85 else space(r)
    if op == '/' and right.startswith('(*') and gap2 == '':
        gap2 = ' '
    if op == '/' and gap2.startswith('/'):
        gap2 = ' ' + gap2  # (not `///` or `//*`: the division stays)
    return '(%s%s%s%s%s)' % (left, gap1, op, gap2, right)

SPECIAL = [
    '    s += va / 3; s += va/3; s += va /3; s += va/ 3;\n',
    '    { long t = va + 100; t /= 3; t/=2; t /=2; t/= 2; s += t; }\n',
    '    s += va * /**/ 3;\n',
    '    s += va */**/ 3;\n',
    '    s += va *// a comment after a star\n 3;\n',
    '    s += va / *pv;\n',
    '    s += va/ *pv;\n',
    '    s += va/**/ / 2;\n',
    '    s += va //* a comment, not a division */ 2\n    ;\n',
    '    s += va/**// 2;\n',
    '    s += va /// three slashes\n    ;\n',
    '    s += (va//\n    );\n',
    '    s += va; // a comment with */ inside\n',
    '    s += va; // a comment with /* inside\n',
    "    s += va; // it's a comment with a quote\n",
    '    s += va; // "a string" in a comment\n',
    '    s += va; // #define NOT_A_DIRECTIVE 1\n',
    '    s += va;// no space before\n',
    '    s += va; //\n',
    '    s += sizeof(int*)/sizeof(int);\n',
    '    s += (long)(sizeof arr / sizeof arr[0]);\n',
    '    s += 100/va*2;\n',
    '    s += va/(vb|1)/(vc|1);\n',
]

def directive(r):
    pick = r.random()
    if pick < 0.3:
        return '#define LOCAL_%d %d // a comment after a #define\n' % (r.randint(0, 99), r.randint(0, 999))
    if pick < 0.5:
        return '#if 1 // a comment after #if\nstatic const int local_%d = 3; // and after a line\n#endif // the end\n' % r.randint(0, 999999)
    if pick < 0.97:
        return '#undef LOCAL_%d // gone\n' % r.randint(0, 99)
    return '# // a null directive with a comment\n'

def make_unit(r):
    text = ''
    if r.random() < 0.3:
        text += line_comment(r)
    if r.random() < 0.3:
        text += ' ' * r.randint(0, 63) + '\n'
    text += '#include <sys_comments.h> // the header\n'
    for _ in range(r.randint(0, 6)):
        text += space(r) + '\n'
    text += 'static long va = 1000, vb = 37, vc = 11, vd = 5;%s\n' % space(r)
    text += 'static long value_with_a_long_name = 123456;%s\n' % space(r)
    text += 'static long arr[4] = { 4,%s3,%s2, 1 };\n' % (space(r), space(r))
    text += 'struct pts { long f; } pt = { 9 };\n'
    for _ in range(r.randint(0, 4)):
        if r.random() < 0.4:
            text += directive(r)
        text += 'static const long table_%d[] = {' % r.randint(0, 10 ** 9)
        for _ in range(r.randint(1, 30)):
            text += space(r) + r.choice(['1', '0x2a', '077', '12345', '(7/2)', '(100 / 7)', '(9/ 3)', 'LOCAL_ZERO']) + space(r) + ','
        text += '};\n'
    text += 'long run(long x)\n{\n    long s = x;\n    long* pv = &vb;\n'
    for _ in range(r.randint(1, 14)):
        pick = r.random()
        if pick < 0.35:
            text += r.choice(SPECIAL)
        elif pick < 0.7:
            text += '    s +=%s%s;%s\n' % (r.choice([' ', '']), expression(r), r.choice(['', ' ', ' ' + line_comment(r).rstrip('\n')]))
        elif pick < 0.85:
            text += space(r) + '\n'
        else:
            text += '    s = s * 31 + %s;\n' % r.choice(['va', 'vb', 'arr[2]', 'pt.f', 'value_with_a_long_name'])
        if r.random() < 0.1:
            text += ' ' * r.randint(0, 120) + '\n'
    text += '    return (long)(s % 1000000007);\n}\n'
    pick = r.random()
    if pick < 0.25:
        # The text's end inside a line comment, with no newline.
        text += '// the last line, no newline' + comment_text(r)
    elif pick < 0.35:
        text += line_comment(r).rstrip('\n')
    elif pick < 0.45:
        text += '// spliced at the end\\'
    header = '#define LOCAL_ZERO 0 // a header macro\nstatic long sys_value = 3; // the header'
    if r.random() < 0.5:
        header += ' ' + comment_text(r)
        if r.random() < 0.5:
            header += '\n' + line_comment(r) + 'static long sys_other = 4;\n'
    if r.random() < 0.5:
        header += '\n'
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
    return (p.returncode, reason, digest, p.stderr.decode(errors='replace').replace(tag + '.o', 'X.o').replace(tag + '.bails', 'X.bails'))

r = random.Random(seed)
written = left = differ = 0
reasons = {}
for n in range(count):
    if STOP and differ >= STOP:
        count = n
        break
    header, text = make_unit(r)
    open(os.path.join(work, 'sys', 'sys_comments.h'), 'w', newline='').write(header)
    source = os.path.join(work, 'unit.c')
    open(source, 'w', newline='').write(text)
    for quiet in (False, True):
        a = compile_with(base, source, quiet, 'base')
        b = compile_with(head, source, quiet, 'head')
        if a != b:
            differ += 1
            keep = os.path.join(work, 'differ-%d-%d%s.c' % (seed, n, '-w' if quiet else ''))
            open(keep, 'w', newline='').write(text)
            open(keep + '.h', 'w', newline='').write(header)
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
                if os.environ.get('BUSTER_FUZZ_KEEP_LEFT'):
                    keep = os.path.join(work, 'left-%d-%d.c' % (seed, n))
                    open(keep, 'w', newline='').write(text)
                    open(keep + '.h', 'w', newline='').write(header)
                    open(keep + '.why', 'w').write(key + '\n' + a[3])
print('seed %d: %d units, %d written by the path, %d left or failed, %d differ' % (seed, count, written, left, differ))
for key, value in sorted(reasons.items(), key=lambda kv: -kv[1])[:10]:
    print('   %5d %s' % (value, key[:150]))
