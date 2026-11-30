import random, sys, os
out = sys.argv[1]; count = int(sys.argv[2]); seed = int(sys.argv[3])
random.seed(seed)
os.makedirs(out, exist_ok=True)
PRE = r'''#include <stdarg.h>
typedef void (*N)(void) __attribute__((noreturn));
typedef void (*R)(void);
typedef void *(*V)(void);
typedef N (*G)(void);
struct S { N cb; R rb; int i; } s, *ps;
struct T { int a; } st;
__attribute__((noreturn)) void die(void);
_Noreturn void quit(void);
void go(void);
N np; R rp; V h; G gn;
N tab[4]; R rtab[4];
N get(void);
R rget(void);
int c, i, *ip;
void abort(void);
'''
FN = ['die', 'quit', 'go', 'np', 'rp', 'h', 'abort', 's.cb', 's.rb', 'ps->cb', 'tab[i]', 'rtab[1]', 'get()', 'rget()', 'gn()', '(void *)0', '0', 'c',
      'tab', 'i[tab]', '0[rtab]', '*np', '&die', 'h()', 'ip', 'va_arg(ap, N)', 'va_arg(ap, V)']
ERR = ['st', 'undeclared_name', '1.5', 's', '"str"', 'st.a()', 'c()']
TYPES = ['N', 'R', 'V', 'void *', 'int', 'G']

def atom(err):
    if err and random.random() < 0.08:
        return random.choice(ERR)
    return random.choice(FN)

def expr(d, err):
    if d <= 0 or random.random() < 0.15:
        return atom(err)
    k = random.randrange(19)
    a = lambda: expr(d - 1, err)
    if k == 0: return '(c ? %s : %s)' % (a(), a())
    if k == 1: return '(0, %s)' % a()
    if k == 2: return '(%s)' % a()
    if k == 3: return '*%s' % a()
    if k == 4: return '&%s' % a()
    if k == 5: return '__extension__ %s' % a()
    if k == 6: return '({ %s; })' % a()
    if k == 7: return '({ int y = 0; y++; %s; })' % a()
    if k == 8: return '_Generic(0, int: %s)' % a()
    if k == 9: return '(%s)%s' % (random.choice(TYPES), a())
    if k == 10: return '((V)%s())' % a()
    if k == 11: return '%s()' % a()
    if k == 12: return '(%s)[0]' % a()
    if k == 13: return '0[%s]' % a()
    if k == 14: return '(%s ?: %s)' % (a(), a())
    if k == 15: return '((N)%s())' % a()
    if k == 17: return '(__builtin_constant_p(%s) ? %s : %s)' % (a(), a(), a())
    if k == 18: return '(__builtin_constant_p(x), %s)' % a()
    return '(c ? (%s, %s) : %s)' % (a(), a(), a())

def stmt(err):
    callee = expr(random.randrange(1, 7), err)
    k = random.randrange(8)
    if k == 0: return '(%s)();' % callee
    if k == 1: return 'x = ((%s)(), 1);' % callee
    if k == 2: return '(%s)(), (%s)();' % (callee, expr(random.randrange(1, 5), err))
    if k == 3: return 'if (x) (%s)();' % callee
    if k == 4: return '(void)(%s)();' % callee
    if k == 5: return 'int y%d = ((%s)(), 2);' % (random.randrange(100), callee)
    if k == 6: return '({ (%s)(); });' % callee
    return '(%s)(%s);' % (callee, random.choice(['', '1', 'x', 'undeclared_arg']))

for n in range(count):
    err = random.random() < 0.4
    body = []
    shape = random.randrange(5)
    s1 = stmt(err)
    if shape == 0: body = ['case 1: %s __attribute__((fallthrough));' % s1, 'case 2: return 0;']
    elif shape == 1: body = ['case 1: %s __attribute__((fallthrough)); x++;' % s1, 'case 2: return 0;']
    elif shape == 2: body = ['case 1: return 0; __attribute__((fallthrough)); %s' % s1, 'case 2: return 0;']
    elif shape == 3: body = ['case 1: %s %s __attribute__((fallthrough));' % (s1, stmt(err)), 'case 2: x--;', 'default: return 1;']
    else: body = ['case 1: { %s } __attribute__((fallthrough)); x += 2;' % s1, 'case 2: return 0;']
    src = PRE + 'int f(int x, ...) {\n va_list ap; va_start(ap, x);\n switch (x) {\n ' + '\n '.join(body) + '\n }\n va_end(ap);\n return x;\n}\n'
    with open(os.path.join(out, 'g%05d.c' % n), 'w') as f: f.write(src)
