# Whether a debugger stops at the same places when rows are marked by a simpler rule than clang's: two test programs
# with their line tables rewritten, then 'next', 'step' and a breakpoint on every line in gdb and lldb.
#   python3 -I stepping.py
import concurrent.futures
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import assemble, line_rows, must, path, put, run

SPREAD = r'''extern int puts(const char *);
#define SQR(x) ((x) * (x))
#define BOTH(a, b) do { total += (a); total += (b); } while (0)
static int total;
static int add(int a, int b) { return a + b; }
static int pick(int v)
{
    switch (v)
    {
        case 0: return 10;
        case 1:
            total += 1;
            /* fall through */
        case 2:
            total += 2;
            break;
        default:
            total -= v;
    }
    return total;
}
static int rec(int n)
{
    return n <= 1 ? 1
                  : n * rec(n - 1);
}
static int loops(int n)
{
    int s = 0;
    for (int i = 0; i < n; i++) s += i;
    for (int i = 0;
         i < n;
         i++)
    {
        if (i == 1) continue;
        s += SQR(i);
    }
    int k = 0;
    do {
        k++;
        if (k == 2)
            goto out;
    } while (k < 5);
out:
    while (n-- > 0 &&
           s < 100)
        s += add(n,
                 pick(n));
    BOTH(s,
         k);
    return s;
}
int main(int argc, char **argv)
{
    int a[3] = { 1, 2,
                 argc };
    int r = add(add(a[0], a[1]),
                add(a[2],
                    rec(3)));
    r += loops(3)
         + (argc > 1 ? a[0]
                     : a[1]);
    struct { int x, y; } p = { r, 2 };
    p.x = p.y; p.y = p.x + 1;
    return p.x + p.y == 5 ?
        0 : 1;
}
'''
ONE_LINE = r'''static int g(int v) { return v + 1; }
static int h(int v) { return g(v) * g(v + 1); }
static int one(int n) { int s = 0; while (n) { s += g(n); n--; } return s; }
static int two(int n)
{
    int s = 0;
    while (n > 0) { s += g(n); n -= 1; }
    do s += h(s & 3); while (s < 40);
    for (;;) { if (g(s) > 60) break; s += 7; }
    if (g(s) > 3) s = h(1); else s = h(2);
    s = g(g(g(s))) + (g(s) > 5 ? h(3) : h(4));
    int t = g(s) && h(s) || g(1);
    switch (g(t)) { case 1: s = 1; break; case 2: s = h(5); break; default: s = 3; }
    return g(s) + g(t);
}
int main(void)
{
    int r = one(2);
    r += two(2); r += one(1);
    return h(r) > 0 ? 0 : g(r);
}
'''


def rewrite(text, rule):
    """clang's assembly with every row's mark set by the rule; prologue_end and epilogue_begin stay."""
    out, last, called = [], None, False
    for l in text.split('\n'):
        m = re.match(r'(\t\.loc\t\d+ )(\d+) (\d+)(.*)$', l)
        if m:
            line = int(m.group(2))
            mark = {'line changes': line != 0 and line != last, 'every row': True, 'all but the return address': line != 0 and not (line == last and called)}[rule]
            if line and line != last:
                called = False
            flags = ''.join(' ' + f for f in ('prologue_end', 'epilogue_begin') if f in m.group(4))
            l = '%s%d %s%s is_stmt %d' % (m.group(1), line, m.group(3), flags, mark)
            last = line or last
        elif l.startswith('.Lfunc_begin'):
            last, called = None, False
        elif l.startswith('\tcall'):
            called = True
        out.append(l)
    return '\n'.join(out)


def link(text, name):
    must(['clang', '-no-pie', assemble(text, name + '.o'), '-o', path(name)])
    return path(name)


GDB = ['gdb', '-nx', '-batch', '-ex', 'set debuginfod enabled off', '-ex', 'set confirm off']


def gdb_stops(exe, command, n):
    return re.findall(r'^(\d+)\t', run([*GDB, '-ex', 'break main', '-ex', 'run', *['-ex', command] * n, exe]), re.M)


def lldb_stops(exe, command, n):
    return re.findall(r'frame #0: .*? at \S*?:(\d+)(?::\d+)?', run(['lldb', '-b', '-o', 'b main', '-o', 'run', *['-o', command] * n, exe]))


def gdb_breaks(exe, lines):
    return re.findall(r'(0x[0-9a-f]{16}) in \w+ at \S+?:(\d+)', run([*GDB, *sum((['-ex', 'break %d' % l] for l in range(1, lines + 1)), []), '-ex', 'info breakpoints', exe]))


def lldb_breaks(exe, lines, name):
    return re.findall(r'address = \S+?\[(0x\w+)\]', run(['lldb', '-b', *sum((['-o', 'breakpoint set -f %s -l %d' % (name, l)] for l in range(1, lines + 1)), []), '-o', 'breakpoint list', exe]))


with concurrent.futures.ThreadPoolExecutor(4) as pool:
    for name, source, steps in (('statements over several lines', SPREAD, 150), ('several statements on a line', ONE_LINE, 170)):
        file = put('p%d.c' % steps, source)
        text = must(['clang', '-O0', '-g', '-S', file, '-o', '-']).decode()
        lines = source.count('\n')
        tests = {
            'gdb next': lambda e: gdb_stops(e, 'next', 30), 'gdb step': lambda e: gdb_stops(e, 'step', steps), 'gdb break': lambda e: gdb_breaks(e, lines),
            'lldb next': lambda e: lldb_stops(e, 'next', 30), 'lldb step': lambda e: lldb_stops(e, 'step', steps), 'lldb break': lambda e: lldb_breaks(e, lines, os.path.basename(file)),
        }
        clang = link(text, 'clang%d' % steps)
        base = {k: pool.submit(f, clang) for k, f in tests.items()}
        marks = lambda e: '%d of %d rows marked' % (sum('is_stmt' in f for *_, f in line_rows(e)), len(line_rows(e)))
        print('== %s; clang: %s' % (name, marks(clang)))
        for rule in ('line changes', 'every row', 'all but the return address'):
            exe = link(rewrite(text, rule), 'v%d-%s' % (steps, rule.replace(' ', '-')))
            got = {k: pool.submit(f, exe) for k, f in tests.items()}
            print('  %-27s %-24s %s' % (rule, marks(exe), ', '.join('%s: %s' % (k, '%d the same' % len(base[k].result()) if base[k].result() == got[k].result() else 'DIFFERENT (%d and %d)' % (len(base[k].result()), len(got[k].result()))) for k in tests)))
