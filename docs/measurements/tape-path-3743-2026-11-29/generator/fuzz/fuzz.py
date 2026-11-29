# fuzz.py SEED: a random C program without undefined behaviour (wrapping arithmetic is compiled with -fwrapv, shift
# counts are masked, divisors are nonzero and never -1, floating values stay finite, conversions of floating values
# to integers are of bounded values, side effects are whole statements). It prints checksums; the generator's
# program and clang's must print the same.
import random, sys
seed = int(sys.argv[1]); R = random.Random(seed)
SMALL = len(sys.argv) > 2   # few short functions, for a difference a person can read
INTS = ['char', 'signed char', 'unsigned char', 'short', 'unsigned short', 'int', 'unsigned', 'long', 'unsigned long']
FLOATS = ['float', 'double']
ALL = INTS + FLOATS
def is_float(t): return t in FLOATS
def const(t):
    if is_float(t): return R.choice(['0.5', '1.25', '-2.5', '3.0', '100.125', '-0.0078125', '7.0', '1e3']) + ('f' if t == 'float' else '')
    v = R.choice([0, 1, 2, 3, 5, 7, 8, 15, 16, 31, 63, 64, 100, 127, 128, 255, 256, 1000, 32767, 32768, 65535, 65536, 0x7fffffff, 0x80000000, 0xffffffff, 0x100000000, 0x7fffffffffffffff, R.randrange(1 << 16), R.randrange(1 << 32), R.randrange(1 << 63)])
    if v > 0x7fffffff: s = '%dul' % v if 'unsigned' in t or v > 0x7fffffffffffffff else '%dl' % v
    else: s = str(v) + R.choice(['', '', 'u', 'l', 'ul'])
    return R.choice(['', '', '-']) + s

class Scope:
    def __init__(self): self.vars = []   # (expr text, type, assignable)
    def pick(self, want_float=None, assignable=False):
        c = [v for v in self.vars if (want_float is None or is_float(v[1]) == want_float) and (not assignable or v[2])]
        return R.choice(c) if c else None

structs = "typedef struct Inner { short s; unsigned char uc; long l; float f; } Inner;\ntypedef struct Rec { int i; char c; unsigned long ul; double d; Inner in; unsigned u[4]; short sh; signed char sc; } Rec;\n"
REC_FIELDS = [('i', 'int'), ('c', 'char'), ('ul', 'unsigned long'), ('d', 'double'), ('in.s', 'short'), ('in.uc', 'unsigned char'), ('in.l', 'long'), ('in.f', 'float'), ('sh', 'short'), ('sc', 'signed char')]
funcs = []   # (name, return type, param types, pure): a pure function writes no global, so that a call of it inside an
             # expression can't change an operand the expression has yet to read (the order is unspecified in C)
PURE = [True]   # the function being written calls only pure functions inside expressions

def expr(sc, depth, want_float):
    # Returns text of an expression; of a floating type iff want_float.
    if depth <= 0 or R.random() < 0.15:
        v = sc.pick(want_float) if R.random() < 0.8 else None
        if v: return v[0]
        return const(R.choice(FLOATS) if want_float else R.choice(INTS))
    k = R.random()
    if want_float:
        if k < 0.45: return '(%s %s %s)' % (expr(sc, depth - 1, True), R.choice(['+', '-', '*']), expr(sc, depth - 1, R.random() < 0.8))
        if k < 0.55: return '(%s)%s' % (R.choice(FLOATS), expr(sc, depth - 1, R.random() < 0.5))
        if k < 0.65: return '(%s ? %s : %s)' % (expr(sc, depth - 1, R.random() < 0.3), expr(sc, depth - 1, True), expr(sc, depth - 1, R.random() < 0.7))
        if k < 0.72: return '(- %s)' % expr(sc, depth - 1, True)
        if k < 0.80: return '(%s / %s)' % (expr(sc, depth - 1, True), R.choice(['2.0', '4.0f', '-8.0', '0.5', '3.0']))
        if k < 0.92 and funcs:
            c = [f for f in funcs if is_float(f[1]) and f[3]]
            if c: return call(sc, depth, R.choice(c))
        return '((%s)%s * %s)' % (R.choice(FLOATS), expr(sc, depth - 1, False), const('double'))
    if k < 0.30: return '(%s %s %s)' % (expr(sc, depth - 1, False), R.choice(['+', '-', '*', '&', '|', '^']), expr(sc, depth - 1, False))
    if k < 0.38: return '(%s %s (%s & %d))' % (expr(sc, depth - 1, False), R.choice(['<<', '>>']), expr(sc, depth - 1, False), R.choice([7, 15, 31]))
    if k < 0.44: return '((unsigned long)%s %s ((unsigned)%s | 1u))' % (expr(sc, depth - 1, False), R.choice(['/', '%']), expr(sc, depth - 1, False))
    if k < 0.48: return '(%s %s %s)' % (expr(sc, depth - 1, False), R.choice(['/', '%']), R.choice(['3', '7', '10', '16', '255', '1000l', '-5', '3u', '11ul']))
    if k < 0.58: f = R.random() < 0.3; return '(%s %s %s)' % (expr(sc, depth - 1, f), R.choice(['<', '>', '<=', '>=', '==', '!=']), expr(sc, depth - 1, f if f else False))
    if k < 0.66: return '(%s %s %s)' % (expr(sc, depth - 1, R.random() < 0.2), R.choice(['&&', '||']), expr(sc, depth - 1, R.random() < 0.2))
    if k < 0.72: return '(%s %s)' % (R.choice(['-', '~', '!']), expr(sc, depth - 1, False))
    if k < 0.76: return '(!%s)' % expr(sc, depth - 1, True)
    if k < 0.84: return '(%s)%s' % (R.choice(INTS), expr(sc, depth - 1, False))
    if k < 0.90: return '(%s ? %s : %s)' % (expr(sc, depth - 1, R.random() < 0.3), expr(sc, depth - 1, False), expr(sc, depth - 1, False))
    if k < 0.93:
        v = sc.pick(True)
        if v:
            # A floating value converted to an integer type only inside the type's range (outside is undefined).
            t, low, high = R.choice([('int', '-2e9', '2e9'), ('long', '-9e18', '9e18'), ('short', '-32000', '32000'), ('unsigned char', '0', '255'), ('unsigned', '0', '4e9'), ('unsigned long', '0', '1.8e19'), ('signed char', '-127', '127')])
            return '(%s >= %s && %s <= %s ? (%s)%s : 0)' % (v[0], low, v[0], high, t, v[0])
    if funcs:
        c = [f for f in funcs if not is_float(f[1]) and f[3]]
        if c: return call(sc, depth, R.choice(c))
    return const(R.choice(INTS))

budget = [0]   # call sites left in the function being written: every function calling the earlier ones many times
               # in loops makes a program that runs for minutes
def call(sc, depth, f):
    if budget[0] <= 0: return const('double' if is_float(f[1]) else 'int')
    budget[0] -= 1
    return '%s(%s)' % (f[0], ', '.join(expr(sc, min(depth - 1, 2), is_float(t)) for t in f[2]))

def statements(sc, depth, out, indent, loop_depth=0):
    for _ in range(R.randrange(1, 3) if SMALL else R.randrange(2, 6)):
        k = R.random()
        pad = '    ' * indent
        if k < 0.18:
            t = R.choice(ALL); name = 'v%d' % len(sc.vars)
            out.append('%s%s %s = %s;' % (pad, t, name, expr(sc, 3, is_float(t))))
            sc.vars.append((name, t, True))
        elif k < 0.50:
            v = sc.pick(None, True)
            if not v: continue
            if is_float(v[1]): out.append('%s%s %s %s;' % (pad, v[0], R.choice(['=', '=', '+=', '-=', '*=']), expr(sc, 4, R.random() < 0.8)))
            else:
                op = R.choice(['=', '=', '=', '+=', '-=', '*=', '&=', '|=', '^=', '<<=', '>>='])
                rhs = expr(sc, 4, False)
                if op in ('<<=', '>>='): rhs = '(%s & 7)' % expr(sc, 3, False)
                out.append('%s%s %s %s;' % (pad, v[0], op, rhs))
        elif k < 0.56:
            v = sc.pick(False, True)
            if v: out.append('%s(%s)%s;' % (pad, v[0], R.choice(['++', '--'])) if R.random() < 0.5 else '%s%s(%s);' % (pad, R.choice(['++', '--']), v[0]))
        elif k < 0.70 and depth > 0:
            out.append('%sif (%s)' % (pad, expr(sc, 3, R.random() < 0.2))); out.append(pad + '{')
            n = len(sc.vars); statements(sc, depth - 1, out, indent + 1, loop_depth); del sc.vars[n:]
            out.append(pad + '}')
            if R.random() < 0.5:
                out.append(pad + 'else'); out.append(pad + '{')
                n = len(sc.vars); statements(sc, depth - 1, out, indent + 1, loop_depth); del sc.vars[n:]
                out.append(pad + '}')
        elif k < 0.80 and depth > 0 and loop_depth < 2:
            i = 'i%d' % (loop_depth + indent * 10)
            if R.random() < 0.6: out.append('%sfor (int %s = 0; %s < %d; %s++)' % (pad, i, i, R.randrange(1, 6), i))
            else: out.append('%sfor (unsigned char %s = %d; %s-- > 0;)' % (pad, i, R.randrange(1, 5), i))
            out.append(pad + '{')
            n = len(sc.vars); sc.vars.append((i, 'int', False)); statements(sc, depth - 1, out, indent + 1, loop_depth + 1)
            if R.random() < 0.3: out.append('%s    if (%s) %s;' % (pad, expr(sc, 2, False), R.choice(['break', 'continue'])))
            del sc.vars[n:]
            out.append(pad + '}')
        elif k < 0.88 and depth > 0:
            out.append('%sswitch (%s & 7)' % (pad, expr(sc, 3, False))); out.append(pad + '{')
            for c in sorted(R.sample(range(8), R.randrange(1, 6))):
                out.append('%s    case %d:' % (pad, c))
                n = len(sc.vars); out.append(pad + '    {'); statements(sc, 0, out, indent + 2, loop_depth); out.append(pad + '    }'); del sc.vars[n:]
                if R.random() < 0.8: out.append(pad + '        break;')
            if R.random() < 0.6:
                v = sc.pick(False, True)
                if v: out.append('%s    default: %s ^= %s; break;' % (pad, v[0], expr(sc, 2, False)))
            out.append(pad + '}')
        elif PURE[0]:
            v = sc.pick(False, True)
            if v: out.append('%s%s ^= %s;' % (pad, v[0], expr(sc, 4, False)))
        else:
            impure = [f for f in funcs if not f[3]]
            if impure and R.random() < 0.5 and budget[0] > 0:
                f = R.choice(impure); t = 't%d' % len(out)
                if is_float(f[1]): out.append('%s{ %s %s = %s; sink = sink * 31 + (unsigned long)(%s > 0 && %s < 1e18 ? %s * 16.0 : 3); }' % (pad, f[1], t, call(sc, 3, f), t, t, t))
                else: out.append('%s{ %s %s = %s; sink = sink * 31 + (unsigned long)%s; }' % (pad, f[1], t, call(sc, 3, f), t))
            else:
                t = 't%d' % len(out)
                out.append('%s{ unsigned long %s = (unsigned long)%s; sink = sink * 31 + %s; }' % (pad, t, expr(sc, 4, False), t))
            if R.random() < 0.5:
                v = sc.pick(True)
                if v: out.append('%s{ double t = %s; fsink += t; }' % (pad, v[0]))

out = ['#include <stdio.h>', structs, 'static unsigned long sink;', 'static double fsink;']
G = Scope()
for i in range(R.randrange(4, 10)):
    t = R.choice(ALL); out.append('static %s g%d = %s;' % (t, i, const(t))); G.vars.append(('g%d' % i, t, True))
out.append('static int ga[8] = { 1, -2, 3, -4, 5, -6, 7, -8 };'); out.append('static unsigned short gs[4] = { 65535, 1, 300, 40000 };'); out.append('static double gd[4] = { 0.5, -1.5, 2.25, 100.0 };')
out.append('static Rec grec = { -3, 100, 0xfedcba9876543210ul, 2.5, { -300, 200, -5000000000l, 1.5f }, { 1, 2, 3, 0xffffffffu }, -7, -100 };'); out.append('static Rec* gp = &grec;')
def with_aggregates(sc, idx):
    sc.vars += [('ga[%s & 7]' % idx, 'int', True), ('gs[%s & 3]' % idx, 'unsigned short', True), ('gd[%s & 3]' % idx, 'double', True), ('grec.u[%s & 3]' % idx, 'unsigned', True)]
    sc.vars += [('grec.' + f, t, True) for f, t in REC_FIELDS] + [('gp->' + f, t, True) for f, t in REC_FIELDS[:6]]
for fi in range(R.randrange(1, 3) if SMALL else R.randrange(4, 9)):
    rt = R.choice(ALL); params = [R.choice(ALL) for _ in range(R.randrange(0, 9))]
    name = 'f%d' % fi
    budget[0] = 3
    PURE[0] = R.random() < 0.5
    sc = Scope(); sc.vars = [(v[0], v[1], not PURE[0]) for v in G.vars] + [('p%d' % i, t, True) for i, t in enumerate(params)]
    ints = [v for v in sc.vars if not is_float(v[1])]
    n_before = len(sc.vars)
    with_aggregates(sc, R.choice(ints)[0] if ints else '1')
    if PURE[0]: sc.vars[n_before:] = [(v[0], v[1], False) for v in sc.vars[n_before:]]
    body = []
    if R.random() < 0.5:
        body.append('    Rec local = grec;'); body.append('    Rec* lp = &local;')
        sc.vars += [('local.' + f, t, True) for f, t in REC_FIELDS] + [('lp->' + f, t, True) for f, t in REC_FIELDS[4:]]
    if R.random() < 0.5:
        body.append('    long la[4] = { %s, %s, 3 };' % (expr(sc, 2, False), expr(sc, 2, False))); body.append('    long* lq = la + 1;')
        sc.vars += [('la[%d]' % R.randrange(4), 'long', True), ('lq[%d]' % R.randrange(-1, 3), 'long', True), ('*lq', 'long', True)]
    statements(sc, 1 if SMALL else 2, body, 1)
    body.append('    return %s;' % expr(sc, 3 if SMALL else 4, is_float(rt)))
    out.append('static %s %s(%s)' % (rt, name, ', '.join('%s p%d' % (t, i) for i, t in enumerate(params)) or 'void')); out.append('{'); out += body; out.append('}')
    funcs.append((name, rt, params, PURE[0]))
out.append('int main(void)'); out.append('{')
M = Scope(); M.vars = list(G.vars)
PURE[0] = False
for r in range(1 if SMALL else 3):
    for f in funcs:
        budget[0] = 100
        c = call(M, 3, f)
        if is_float(f[1]): out.append('    { double r = %s; printf("%s %%.17g %%lx\\n", r, sink); }' % (c, f[0]))
        else: out.append('    { unsigned long r = (unsigned long)%s; printf("%s %%lx %%lx\\n", r, sink); }' % (c, f[0]))
out.append('    printf("globals %lx %.17g' + ''.join(' %lx' if not is_float(v[1]) else ' %.17g' for v in G.vars) + '\\n", sink, fsink' + ''.join(', (unsigned long)%s' % v[0] if not is_float(v[1]) else ', (double)%s' % v[0] for v in G.vars) + ');')
out.append('    printf("aggregates %d %d %g %d %lx %g %d %ld %g %u\\n", ga[3], gs[2], gd[1], grec.i, grec.ul, grec.d, grec.in.s, grec.in.l, (double)grec.in.f, grec.u[2]);')
out.append('    return 0;'); out.append('}')
print('\n'.join(out))
