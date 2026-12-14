#!/usr/bin/env python3
# Random uses of assert-like macros compiled by two builds of the compiler (#3743's plans with a # of a marker, a
# __LINE__ and a __FILE__ made at each use): the verdict (the tape path's reason for leaving, or none), the exit status,
# what is printed and the object must be the same, with -w and without. The macros: glibc's GNU C assert and its
# ISO form, a wrapper of either (Zydis's ZYAN_ASSERT), wrappers of wrappers, ones with __LINE__ or __FILE__ alone, a
# variadic one with #__VA_ARGS__, a # of more than a marker, __COUNTER__, a paste of __LINE__ through a second macro,
# a macro defined again between uses. The uses: in functions of the unit, of a header it includes and of a system
# header; arguments of names, numbers, strings and characters with escapes, comments, new lines, splices (one before
# the `)`), parentheses and commas, object-like macros (a system header's lazy ones among them, which the lexer may
# make their one token), function-like ones, empty ones; #line between them.
# Usage: asrt_fuzz.py BASE HEAD SEED COUNT
import hashlib, os, random, subprocess, sys

base, head, seed, count = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
work = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'awork-%d' % seed)
os.makedirs(os.path.join(work, 'sys'), exist_ok=True)
STOP = int(os.environ.get('BUSTER_FUZZ_STOP', '0'))
TIMEOUT = int(os.environ.get('BUSTER_FUZZ_TIMEOUT', '60'))

NOTE = '''static unsigned long acc;
static void note(const char* e, const char* f, unsigned l)
{
    for (const char* p = e; *p; p++) acc = acc * 31u + (unsigned char)*p;
    for (const char* p = f; *p; p++) acc = acc * 37u + (unsigned char)*p;
    acc = acc * 41u + l;
}
'''

MACROS = [
    # glibc's GNU C assert, and its ISO form
    '#define A1(expr) ((void) sizeof ((expr) ? 1 : 0), __extension__ ({ if (expr) ; else note (#expr, __FILE__, __LINE__); }))',
    '#define A2(expr) ((expr) ? (void) (0) : note (#expr, __FILE__, __LINE__))',
    # wrappers, as Zydis's ZYAN_ASSERT is assert's
    '#define W1(c) A1(c)',
    '#define W2(c) A2(c)',
    '#define WW(c) W1(c)',
    # __LINE__ or __FILE__ alone, both in the other order, a string of a marker alone
    '#define HL(x) (note("", "", __LINE__ + (x)))',
    '#define HF(x) (note(__FILE__, #x, 7))',
    '#define FL(x) (note(__FILE__, __FILE__, __LINE__ * 3 + __LINE__), note(#x, #x, 1))',
    # variadic, with #__VA_ARGS__
    '#define AV(...) ((__VA_ARGS__) ? (void)0 : note(#__VA_ARGS__, __FILE__, __LINE__))',
    # a # of more than a marker (no plan), __COUNTER__ (no plan)
    '#define AS(c) A2(c && 1)',
    '#define AC(c) (note(#c, __FILE__, __COUNTER__))',
    # __LINE__ pasted through a second macro (no plan), and spelled through one
    '#define CAT(a, b) a ## b',
    '#define XCAT(a, b) CAT(a, b)',
    '#define PL(c) (note(#c, "", (unsigned)XCAT(0x, __LINE__)))',
    '#define STR(x) #x',
    '#define XSTR(x) STR(x)',
    '#define SL(c) (note(#c, XSTR(__LINE__), __LINE__))',
]

def argument(r, depth=0):
    pick = r.random()
    if pick < 0.25:
        return r.choice(['x', 'y', 'x + 1', 'x == 7', 'y > 3 && y < 2', 'x != x', '(x)', 'x * (y + 2)', 'x, y' if depth else 'x'])
    if pick < 0.35:
        return r.choice(['"s"', '"a \\"quoted\\" \\\\ string"[0] == \'b\'', '\'\\\'\' == x', '\'"\' != 0', 'u8"x"[0]', 'L\'a\' == x', '"tab\\there"[1]'])
    if pick < 0.45:
        return r.choice(['x /* c */ + 1', 'x // c\n  + 2', 'x\n  ==\n  3', 'x \\\n > 9', 'x  ==   4', '  x  '])
    if pick < 0.6:
        return r.choice(['ONE', 'x == ONE', 'SUM', 'x + SUM', 'SYS_ONE', 'x == SYS_ONE', 'SYS_NAME', 'SYS_TWO + x', 'EMPTY x'])
    if pick < 0.68:
        return r.choice(['F(x)', 'F(1) + x', 'G()'])
    if pick < 0.72:
        return r.choice(['', '()', '(x, y)'])
    if pick < 0.78:
        return '__LINE__ > %d' % r.randint(0, 40)
    return '%s %s %s' % (argument(r, depth + 1) if depth < 2 else 'x', r.choice(['+', '==', '&&', '||', '<', '-', '*']), argument(r, depth + 1) if depth < 2 else 'y')

def use(r):
    name = r.choice(['A1', 'A2', 'W1', 'W2', 'WW', 'HL', 'HF', 'FL', 'AV', 'AS', 'AC', 'PL', 'SL', 'W1', 'W2', 'A1'])
    a = argument(r)
    if name == 'AV' and r.random() < 0.3:
        a = a + ', ' + argument(r)
    text = '%s(%s)' % (name, a)
    pick = r.random()
    if pick < 0.08:
        text = '%s(%s\n    )' % (name, a)
    elif pick < 0.12:
        text = '%s(%s \\\n)' % (name, a)
    elif pick < 0.15:
        text = '%s\n  (%s)' % (name, a)
    elif pick < 0.17:
        text = '%s /* c */ (%s)' % (name, a)
    return '    ' + text + ';\n'

def body(r, n):
    text = ''
    for _ in range(n):
        if r.random() < 0.06:
            text += '#line %d%s\n' % (r.randint(1, 5000), r.choice(['', ' "other.c"', ' "dir/name.h"']))
        if r.random() < 0.04:
            text += '#undef W1\n#define W1(c) A%d(c)\n' % r.choice([1, 2])
        text += use(r)
    return text

def make_unit(r):
    header = '#define SYS_ONE 1\n#define SYS_TWO 2\n#define SYS_NAME x\n#define SYS_A(c) A2(c)\n'
    header += 'static void sys_use(long x, long y)\n{\n' + body(r, r.randint(0, 3)).replace('W1(', 'SYS_A(') + '}\n'
    local = 'static void hdr_use(long x, long y)\n{\n' + body(r, r.randint(0, 3)) + '}\n'
    text = ''
    if r.random() < 0.5:
        text += '#line 1 "fixed.c"\n'
    text += NOTE
    text += '\n'.join(MACROS) + '\n'
    text += '#define ONE 1\n#define SUM (1 + 1)\n#define EMPTY\n#define F(a) ((a) + 1)\n#define G() 3\n'
    text += '#include <sys_defs.h>\n#include "local.h"\n'
    text += 'long run(long x, long y)\n{\n' + body(r, r.randint(1, 8)) + '    sys_use(x, y);\n    hdr_use(x, y);\n    return (long)(acc % 1000000007u);\n}\n'
    return header, local, text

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
    header, local, text = make_unit(r)
    open(os.path.join(work, 'sys', 'sys_defs.h'), 'w').write(header)
    open(os.path.join(work, 'local.h'), 'w').write(local)
    source = os.path.join(work, 'unit.c')
    open(source, 'w').write(text)
    for quiet in (False, True):
        a = compile_with(base, source, quiet, 'base')
        b = compile_with(head, source, quiet, 'head')
        if a != b:
            differ += 1
            keep = os.path.join(work, 'differ-%d-%d%s.c' % (seed, n, '-w' if quiet else ''))
            open(keep, 'w').write('/* sys_defs.h:\n' + header.replace('*/', '* /') + '*/\n/* local.h:\n' + local.replace('*/', '* /') + '*/\n' + text)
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
