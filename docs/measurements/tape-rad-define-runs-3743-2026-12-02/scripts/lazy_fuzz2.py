#!/usr/bin/env python3
# Random #define lines in a system header, compiled by two builds of the compiler (#3743's lazy lines that pass a block
# comment): the verdict (the tape path's reason for leaving, or none), the exit status, what is printed and the object
# must be the same, with -w and without. The lines are object-like and function-like, with bodies of numbers, names,
# operators, a division, strings; and comments in every place: after the body, before it, inside it, two of them,
# empty, holding a `/*`, a `*/`-like `* /`, a backslash, non-ASCII bytes, unclosed (running to the next line), or
# followed by a splice. Some macros are used (in a sum), some redefined, some #undef'd, some used in #if.
# lazy_fuzz2: also the forms of a #define's start (a tab after `define`, white space before or after the `#`), a
# header whose last line has no newline, and runs of #define lines in the unit's own file (#3743's run loop).
# Usage: lazy_fuzz2.py BASE HEAD SEED COUNT
import hashlib, os, random, subprocess, sys

base, head, seed, count = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
work = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'zwork2-%d' % seed)
os.makedirs(os.path.join(work, 'sys'), exist_ok=True)
STOP = int(os.environ.get('BUSTER_FUZZ_STOP', '0'))
TIMEOUT = int(os.environ.get('BUSTER_FUZZ_TIMEOUT', '60'))

def comment(r):
    pick = r.random()
    if pick < 0.55:
        return '/* %s */' % r.choice(['Back space', 'File identification byte 0 index', 'x', '', 'a * b', 'see <sys/x.h>', 'a\\b', "it's", '"q"', '1/2', '** note **'])
    if pick < 0.6:
        return '/**/'
    if pick < 0.65:
        return '/* nested /* not */'            # clang's -Wcomment
    if pick < 0.7:
        return '/* caf\u00e9 */'               # non-ASCII inside
    if pick < 0.75:
        return '/* runs on \n   to the next line */'
    if pick < 0.8:
        return '/* a */ /* b */'
    if pick < 0.85:
        return '/*\ttab\t*/'
    if pick < 0.9:
        return '/* * / */'
    return '/* ends with a star **/'

def body(r, names, function):
    pick = r.random()
    if pick < 0.35:
        return r.choice(['1', '0x1f', '077', '12u', '3L', '(16)', '0xff08'])
    if pick < 0.5:
        return '(%s + 1)' % r.choice(['1', '2', 'ONE'])
    if pick < 0.6 and names:
        return r.choice(names)
    if pick < 0.67:
        return '(8 / 2)'                       # a division: no comment
    if pick < 0.72:
        return '"str"'
    if pick < 0.78 and function:
        return '((x) * 2)'
    if pick < 0.84:
        return ''
    if pick < 0.9:
        return '1 + \\\n 2'                    # a splice inside the body
    return '(1 << 3)'

def define_line(r, name, names):
    function = r.random() < 0.3
    head = name + ('(x)' if function else '')
    b = body(r, names, function)
    if function and b and 'x' not in b and r.random() < 0.5:
        b = '((x) + %s)' % (b or '0')
    where = r.random()
    c = comment(r)
    if where < 0.55:
        text = '%s %s %s' % (head, b, c)
    elif where < 0.65:
        text = '%s %s %s' % (head, c, b)
    elif where < 0.72 and b:
        parts = b.split(' ', 1)
        text = '%s %s %s %s' % (head, parts[0], c, parts[1] if len(parts) > 1 else '')
    elif where < 0.77:
        text = '%s %s %s \\\n  + 0' % (head, b or '0', c)   # a splice after the comment
    elif where < 0.8:
        text = '%s%s %s' % (head, c, b)                     # a comment right after the name
    else:
        text = '%s %s' % (head, b)
    start = r.choices(['#define ', '#define\t', '  #define ', '# define ', '#\tdefine ', '#define  '], weights=[70, 8, 6, 6, 4, 6])[0]
    return '%s%s\n' % (start, text.rstrip()), function

def make_unit(r):
    names = []
    funcs = []
    header = '#define ONE 1\n'
    for i in range(r.randint(1, 40)):
        name = 'M%d' % i
        line, function = define_line(r, name, names)
        header += line
        (funcs if function else names).append(name)
        if r.random() < 0.05:
            header += '#undef %s\n' % name
            (funcs if function else names).remove(name)
        elif r.random() < 0.12:
            again, function2 = (line, function) if r.random() < 0.5 else define_line(r, name, names)
            header += again                                 # a redefinition (quiet in a system header)
            if function2 != function:
                (funcs if function else names).remove(name)
                (funcs if function2 else names).append(name)
    if r.random() < 0.15:
        header = header.rstrip('\n')                            # the last line without its newline
    text = '#include <defs.h>\n'
    if r.random() < 0.3:
        text += '#include <defs.h>\n'                        # no guard: every line defined again (X11's keysymdef.h)
    if r.random() < 0.15 and (names or funcs):
        pick = r.choice(names + funcs)
        text += '#define %s 77\n' % pick                     # defined again in the unit's file: compared there
        if pick in funcs:
            funcs.remove(pick)
            names.append(pick)
    uses = []
    if r.random() < 0.4:
        for i in range(r.randint(1, 12)):                     # a run of #define lines in the unit's own file
            line, function = define_line(r, 'U%d' % i, names)
            text += line
            if not function and r.random() < 0.5:
                uses.append('(long)(U%d + 0)' % i)
    for name in r.sample(names, min(len(names), r.randint(0, 8))):
        uses.append('(long)(%s + 0)' % name)
    for name in r.sample(funcs, min(len(funcs), r.randint(0, 4))):
        uses.append('(long)(%s(3) + 0)' % name)
    if names and r.random() < 0.2:
        text += '#if %s\nlong in_if = 1;\n#else\nlong in_if = 2;\n#endif\n' % r.choice(names)
    text += 'long run(void)\n{\n    return 0%s;\n}\n' % ''.join(' + ' + u for u in uses)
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
