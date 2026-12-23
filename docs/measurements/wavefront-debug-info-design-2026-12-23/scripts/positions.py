# clang's rules for the position of a macro's tokens, of #line, and of its -g options, and whether its token dump can
# check every token's position.
#   python3 -I positions.py
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import DWARFDUMP, READELF, WORK, must, path, put, run

CALLS = '''int f(int), g(int), h2(int);
#define ID(x) x
#define INC(x) (g(x) + 1)
#define TWICE(x) (f(x) + f(x))
#define CALL(fn, a) fn(a)
#define CAT(a, b) a##b
#define OBJ g(3)
#define NEST(v) TWICE(INC(v))
#define BODY(v) do { v += f(v); \\
                     v += g(v); } while (0)
int t(int a)
{
    a = TWICE(h2(a));
    a = TWICE(
          INC(a));
    a = NEST(a);
    a = CALL(f,
             g(a));
    a = CAT(h, 2)(a);
    a = OBJ + ID(f(a));
    BODY(a);
#line 100 "other.y"
    a = f(a) +
        g(a);
    return a;
}
'''
text = must(['clang', '-O0', '-g', '-S', put('calls.c', CALLS), '-o', '-']).decode()
loc, files = None, {}
print('where clang puts the calls that macros make')
for l in text.split('\n'):
    m = re.match(r'\t\.file\t(\d+) (?:"[^"]*" )?"([^"]*)"', l)
    if m:
        files[m.group(1)] = os.path.basename(m.group(2))
    m = re.match(r'\t\.loc\t(\d+) (\d+) (\d+)', l)
    loc = m.groups() if m else loc
    m = re.match(r'\tcallq?\t(\w+)', l)
    if m:
        print('  %-3s at %s:%s:%-3s %s' % (m.group(1), files[loc[0]], loc[1], loc[2], CALLS.split('\n')[int(loc[1]) - 1].strip() if files[loc[0]] == 'calls.c' else ''))

TOKENS = '''int f(int), g(int);
#define INC(x) (g(x) + 1)
#define TWICE(x) (f(x) + f(x))
#define NEST(v) TWICE(INC(v))
int t(int a)
{
    a = TWICE(
          INC(a));
    a = NEST(a) + L'x' - 'q';
#line 100 "other.y"
    return a + f(\\
        a);
}
'''
dump, tokens, unread = run(['clang', '-fsyntax-only', '-Xclang', '-dump-tokens', put('tokens.c', TOKENS)]), [], 0
for l in dump.splitlines():
    m = re.match(r"\S+\s+'(.*)'\s+Loc=<(.*)>\s*(?:\[.*)?$", l)
    e = m and re.match(r'(.+?):(\d+):(\d+)(?: <Spelling=(.+?):(\d+):(\d+)>)?$', m.group(2))
    if not m or not e:
        unread += l != ''
        continue
    file, line, col = e.group(1), int(e.group(2)), int(e.group(3))
    # an argument's token is spelled at or after the macro's name in the same file; a body's token isn't
    if e.group(4) == file and (int(e.group(5)), int(e.group(6))) >= (line, col):
        line, col = int(e.group(5)), int(e.group(6))
    tokens.append('%s@%s:%d:%d' % (m.group(1), '' if file.endswith('tokens.c') else file, line, col))
print("clang's token dump: %d tokens with a position, %d lines not read; from `t` on:" % (len(tokens), unread))
print('  ' + ' '.join(tokens[next(k for k, t in enumerate(tokens) if t.startswith('t@')):]))

print('which option wins')
source = put('maps.c', '#line 5 "/old/gen/x.y"\nint f(void) { return 1; }\n')
for flags in (['-g', '-g0'], ['-g0', '-g'], ['-g', '-g1'], ['-g1', '-g'], ['-g3', '-g'], ['-gline-tables-only', '-g'], ['-g', '-gline-tables-only'], ['-g', '-gno-column-info'],
              ['-g', '-fdebug-prefix-map=/old=/a', '-fdebug-prefix-map=/old/gen=/b'], ['-g', '-fdebug-prefix-map=/old/gen=/b', '-fdebug-prefix-map=/old=/a'], ['-g', '-fdebug-prefix-map=%s=/build' % WORK]):
    must(['clang', '-O0', *flags, '-c', source, '-o', path('maps.o')], cwd=WORK)
    d = run([DWARFDUMP, '--debug-info', '--debug-line', path('maps.o')])
    short = lambda t: t.replace(WORK, 'WORK')
    print('  %-80s %s' % (short(' '.join(flags)), 'no debug information' if '.debug_info' not in run([READELF, '-SW', path('maps.o')]) else ', '.join((
        'types' if 'DW_TAG_base_type' in d else 'no types', 'macros' if '.debug_macro' in run([READELF, '-SW', path('maps.o')]) else 'no macros',
        'columns' if re.search(r'^0x\w+\s+\d+\s+[1-9]', d, re.M) else 'no columns', 'compile directory %s' % short(re.search(r'DW_AT_comp_dir\s+\("([^"]*)"', d).group(1)),
        'directories %s' % short(' '.join(re.findall(r'include_directories\[ *\d+\] = "([^"]*)"', d)))))))
