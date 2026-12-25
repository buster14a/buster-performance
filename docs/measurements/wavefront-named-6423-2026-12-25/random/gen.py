# gen.py SEED COUNT OUT: random functions that use the addresses of functions, each once with the names and once with volatile pointers to them.
# OUT.u.c has the functions, OUT.m.c the other functions and main, which compares the two. Prints nothing.
import random, sys
seed, count, out = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
late = len(sys.argv) < 5  # clang takes a function whose weak declaration comes late to be there
R = random.Random(seed)
NAMES = ['ext', 'weakhere', 'weakgone', 'later', 'statlater', 'lateweak'] if late else ['ext', 'weakhere', 'weakgone', 'later', 'statlater']
made = []  # variables of the function that is being written, each set in one place
def fresh(kind):
    made.append((kind, '%s%d' % (kind, len(made) + 10)))
    return made[-1][1]
def name(): return 'N_' + R.choice(NAMES)
def pick(*a): return R.choice(a)()
def P(d):  # a function pointer
    if d <= 0: return R.choice([lambda: name(), lambda: name(), lambda: 'p%d' % R.randrange(3)])()
    return pick(lambda: name(), lambda: name(), lambda: '*' + name(), lambda: '&*' + name(),
                lambda: '(%s = %s)' % (fresh('p'), P(d - 1)),
                lambda: '(%s ? %s : %s)' % (C(d - 1), P(d - 1), P(d - 1)),
                lambda: '(%s ?: %s)' % (P(d - 1), P(d - 1)),
                lambda: '(%s, %s)' % (U(d - 1), P(d - 1)),
                lambda: '((F)%s)' % U(d - 1),
                lambda: 'idf(%s)' % P(d - 1))
def U(d):  # an unsigned long, in parentheses if it needs them
    if d <= 0: return R.choice([lambda: '((U)%s)' % name(), lambda: 'k%d' % R.randrange(4), lambda: 'x', lambda: str(R.choice([0, 1, 2, 3, 7, 255])) + 'ul'])()
    b = lambda: R.choice(['+', '-', '^', '|', '&', '*'])
    return pick(lambda: '((U)%s)' % P(d - 1), lambda: '((U)%s)' % name(), lambda: '((U)%s)' % name(),
                lambda: '(%s %s %s)' % (U(d - 1), b(), U(d - 1)),
                lambda: '(~%s)' % U(d - 1), lambda: '(-%s)' % U(d - 1),
                lambda: '(%s = %s)' % (fresh('k'), U(d - 1)),
                lambda: '(%s %s= %s)' % (fresh('k'), b(), U(d - 1)),
                lambda: '(%s ? %s : %s)' % (C(d - 1), U(d - 1), U(d - 1)),
                lambda: '(%s ?: %s)' % (U(d - 1), U(d - 1)),
                lambda: '(U)(%s)' % C(d - 1), lambda: '(U)(%s)' % C(d - 1),
                lambda: '(%s >> %d)' % (U(d - 1), R.randrange(20)),
                lambda: '((unsigned)%s)' % U(d - 1), lambda: '((unsigned char)%s)' % U(d - 1),
                lambda: 'idu(%s, !!%s, %s)' % (P(d - 1), C(d - 1), U(d - 1)),
                lambda: 'a[%s & 3]' % U(d - 1),
                lambda: '(%s.b = %s)' % (fresh('s'), P(d - 1)),
                lambda: '(%s.w = %s)' % (fresh('s'), P(d - 1)),
                lambda: '({ U r; switch (%s) { case 0: r = k0; break; case 1: r = 11; break; case 2: r = %s; break; default: r = 9; } r; })' % (U(d - 1), U(d - 1)))
def D(d):  # a floating-point value
    if d <= 0: return R.choice(['(double)(U)%s' % name(), '2.5', '(float)(U)%s' % name()])
    return pick(lambda: '(double)%s' % U(d - 1), lambda: '(float)%s' % U(d - 1), lambda: '(long double)%s' % U(d - 1), lambda: '(double)(long)%s' % U(d - 1),
                lambda: '(%s + %s)' % (D(d - 1), D(d - 1)), lambda: '(%s ? %s : %s)' % (C(d - 1), D(d - 1), D(d - 1)))
def C(d):  # something to ask
    if d <= 0: return R.choice([lambda: name(), lambda: '!' + name(), lambda: '(%s == 0)' % name(), lambda: '(%s != 0)' % name(), lambda: '(0 == %s)' % name(), lambda: 'k%d' % R.randrange(4)])()
    return pick(lambda: P(d - 1), lambda: '!%s' % P(d - 1), lambda: '!!%s' % P(d - 1), lambda: '(%s == 0)' % P(d - 1), lambda: '(%s != (void*)0)' % P(d - 1),
                lambda: '(%s %s 0)' % (U(d - 1), R.choice(['==', '!=', '>', '<=', '<', '>='])), lambda: '((long)%s %s 0)' % (U(d - 1), R.choice(['==', '!=', '>', '<=', '<', '>='])),
                lambda: '(%s && %s)' % (C(d - 1), C(d - 1)), lambda: '(%s || %s)' % (C(d - 1), C(d - 1)),
                lambda: '(%s == %s)' % (P(d - 1), P(d - 1)), lambda: '(%s != %s)' % (U(d - 1), U(d - 1)),
                lambda: '((_Bool)%s)' % P(d - 1), lambda: '(%s = %s)' % (fresh('b'), P(d - 1)), lambda: '__builtin_expect(!!%s, 1)' % P(d - 1),
                lambda: '(%s %s %s)' % (D(d - 1), R.choice(['==', '<', '!=']), D(d - 1)), lambda: '(%s ? %s : %s)' % (C(d - 1), C(d - 1), C(d - 1)))
def S(d, ind):  # a statement
    t = '    ' * ind
    e = R.randrange(1, 4)
    simple = [lambda: t + 'k%d = %s;\n' % (R.randrange(4), U(e)), lambda: t + 'k%d ^= %s;\n' % (R.randrange(4), U(e)), lambda: t + 'p%d = %s;\n' % (R.randrange(3), P(e)),
              lambda: t + 'b = %s;\n' % C(e), lambda: t + 'q = %s;\n' % D(e), lambda: t + 'k%d += q == %s;\n' % (R.randrange(4), D(e)), lambda: t + 'a[k1 & 3] = %s;\n' % U(e), lambda: t + 's.b = %s;\n' % P(e)]
    if d <= 0: return R.choice(simple)()
    B = lambda: ''.join(S(d - 1, ind + 1) for _ in range(R.randrange(1, 3)))
    return R.choice(simple + [
        lambda: t + 'if (%s)\n%s{\n%s%s}\n' % (C(e), t, B(), t), lambda: t + 'if (%s)\n%s{\n%s%s}\n%selse\n%s{\n%s%s}\n' % (C(e), t, B(), t, t, t, B(), t),
        lambda: t + 'for (n%d = 0; n%d < 3 && %s; n%d++)\n%s{\n%s%s}\n' % (ind, ind, C(e), ind, t, B(), t),
        lambda: t + 'n%d = 0;\n%sdo\n%s{\n%s%s} while (++n%d < 3 && %s);\n' % (ind, t, t, B(), t, ind, C(e)),
        lambda: t + 'if (%s)\n%s    return %s;\n' % (C(e), t, U(e)),
        lambda: t + 'switch (%s)\n%s{\n%scase 0:\n%s%s    break;\n%scase 1:\n%s%sdefault:\n%s%s}\n' % (U(e), t, t, B(), t, t, B(), t, B(), t)])()
types = '''typedef unsigned long U;
typedef int (*F)(void);
struct S { _Bool b : 1; unsigned r : 9; _Bool w; };
'''
u = [types + '''extern F idf(F p);
extern U idu(F p, int c, U u);
extern int ext(void);
extern int weakhere(void) __attribute__((weak));
extern int weakgone(void) __attribute__((weak));
extern int later(void);
static int statlater(void);
extern int lateweak(void);
extern F volatile v_ext, v_weakhere, v_weakgone, v_later, v_statlater, v_lateweak;
''']
for i in range(count):
    made.clear()
    body = ''.join(S(R.randrange(3), 1) for _ in range(R.randrange(1, 5)))
    words = {'k': '    U %s = 5;\n', 'p': '    F %s = 0;\n', 's': '    struct S %s = { 0 };\n', 'b': '    _Bool %s = 0;\n'}
    use = {'k': ' + %s * %d', 'p': ' + (U)%s * %d', 's': ' + %s.b * %d', 'b': ' + %s * %d'}
    decls = ''.join(words[k] % n for k, n in made)
    sums = ''.join(use[k] % (n, 2 * i + 17) for i, (k, n) in enumerate(made)) + ''.join(' + %s.w * %d' % (n, 2 * i + 18) for i, (k, n) in enumerate(made) if k == 's')
    taken = R.choice(['', '    U* const at = &k0;\n    F* const pt = &p0;\n    (void)*at;\n    (void)*pt;\n'])
    text = '''(U x)
{
    U k0 = x, k1 = 1, k2 = 2, k3 = 3, a[4] = { 1, 2, 3, 4 };
    F p0 = 0, p1 = 0, p2 = 0;
    struct S s = { 0 };
    _Bool b = 0;
    int n1 = 0, n2 = 0, n3 = 0, n4 = 0;
    double q = 0;
%s%s%s    return k0 + k1 * 3 + k2 * 5 + k3 * 7 + a[0] + a[1] * 9 + a[2] * 11 + a[3] * 13 + (U)p0 + (U)p1 * 3 + (U)p2 * 5 + s.b + s.w * 2 + b * 4 + n1 * 8 + n2 * 16 + n3 * 32 + n4 * 64 + (q != 0)%s;
}
''' % (decls, taken, body, sums)
    u.append('U n%d' % i + text.replace('N_', '') + 'U v%d' % i + text.replace('N_', 'v_'))
u.append('''int later(void) { return 4; }
static int statlater(void) { return 5; }
extern int lateweak(void) __attribute__((weak));
F volatile v_statlater = statlater;
''')
open(out + '.u.c', 'w').write('\n'.join(u))
m = [types + '''#include <stdio.h>
F idf(F p) { return p; }
U idu(F p, int c, U u) { return (U)p * 3 + (U)(c != 0) * 5 + u; }
int ext(void) { return 1; }
int weakhere(void) { return 2; }
extern int later(void);
F volatile v_ext = ext, v_weakhere = weakhere, v_weakgone = 0, v_later = later, v_lateweak = 0;
''']
m += ['extern U n%d(U), v%d(U);' % (i, i) for i in range(count)]
m.append('int main(void)\n{\n    static const U in[] = { 0, 1, 2, 77, ~0ul };\n    static U (*const all[][2])(U) = {')
m += ['        { n%d, v%d },' % (i, i) for i in range(count)]
m.append('''    };
    int wrong = 0;
    for (unsigned i = 0; i < sizeof(all) / sizeof(all[0]); i++)
        for (unsigned k = 0; k < 5; k++)
            if (all[i][0](in[k]) != all[i][1](in[k])) { wrong++; printf("wrong: n%u(%lu)\\n", i, in[k]); break; }
    printf("%d of %d functions wrong\\n", wrong, (int)(sizeof(all) / sizeof(all[0])));
    return wrong != 0;
}''')
open(out + '.m.c', 'w').write('\n'.join(m) + '\n')
