#!/usr/bin/env python3
# planfuzz.py SEED COUNT: random systems of function-like macros that call one another and paste, used with
# arguments of every sort and redefined between uses, against clang (oracle.py): the plans' fuzzer.
# A parameter is of class N (name-like: what a ## can take) or A (anything balanced); a body pastes only N
# parameters and passes an A parameter only where an A is taken, so that most units are ones clang accepts.
import random, subprocess, sys, os
seed, count = int(sys.argv[1]), int(sys.argv[2])
rng = random.Random(seed)
os.makedirs('fuzz', exist_ok=True)
idents = ['a', 'b', 'c', 'x', 'y', 'f', 'g', 'v1', 'v2', 'int', 'cos', 'sin', '__', '_t', 'l', 'OBJ0', 'OBJ1', 'OBJ2', 'OBJ3', 'OBJ4', 'F0', 'F1', 'F2', 'F3', 'F4', 'F5']
plain_names = ['a', 'b', 'x', 'f', '__', 'l']
suffixes = ['_t', 'l', '1', 'x', 'a', '2']

def made_name():
    # a name a ## may make: F and a digit (a macro of the system itself), or a plain name and a suffix
    r = rng.random()
    if r < 0.2: return 'F' + rng.choice('012345')
    if r < 0.3: return 'OBJ' + rng.choice('01234')
    return rng.choice(plain_names) + rng.choice(suffixes) + (rng.choice(suffixes) if rng.random() < 0.15 else '')

def made_body(name):
    r = rng.random()
    if r < 0.15: return ''
    if r < 0.35: return rng.choice(['made', 'm1 m2', '1 + 2'])
    if r < 0.45: return rng.choice(['a, b', '(', ')', '(a, b)', 'f ('])
    if r < 0.55: return name
    if r < 0.65: return made_name()
    if r < 0.75: return rng.choice(['F%d' % j for j in range(6)])
    if r < 0.90 and macros:
        callee = rng.choice(list(macros))
        return callee + '(' + ', '.join(rng.choice(plain_names + ['1', '2']) for _ in macros[callee]) + ')'
    return rng.choice(['OBJ%d' % j for j in range(5)])

def object_body(k):
    r = rng.random()
    if r < 0.15: return ''
    if r < 0.50: return rng.choice(plain_names)
    if r < 0.60: return rng.choice(['1', '42', '0x1f'])
    if r < 0.70: return rng.choice(['OBJ%d' % j for j in range(5)])            # another macro, itself too
    if r < 0.78: return rng.choice(['F%d' % j for j in range(6)])               # a function-like macro's name
    if r < 0.86: return rng.choice(['a b', 'a + b', '(a)', '(a, b)', 'a, b', 'x y z'])
    if r < 0.92: return rng.choice(['F0(a)', 'F1(a, b)', 'F2(x)'])
    return rng.choice(['(', ')', 'a (', ') b', ',', 'f (', 'F0 (a)', 'F3'])

def n_arg():
    r = rng.random()
    if r < 0.12: return ''
    if r < 0.50: return rng.choice(plain_names)
    if r < 0.70: return rng.choice(['0', '1', '2', '3', '4', '5'])
    if r < 0.82: return rng.choice(['OBJ%d' % j for j in range(5)])
    if r < 0.88: return rng.choice(['F%d' % j for j in range(6)])
    if r < 0.94: return made_name()
    return rng.choice(['a b', 'int', 'x y'])

def a_arg(depth=0):
    r = rng.random()
    if r < 0.30: return n_arg()
    if r < 0.50: return '(' + ', '.join(n_arg() for _ in range(rng.randrange(1, 4))) + ')'
    if r < 0.60: return rng.choice(['a + b', 'x * (y, 1)', '(a) (b)', '[a, b]'.replace(',', ' ;'), '((a, b), c)', 'a (b)'])
    if r < 0.72 and depth < 2: return use(depth + 1)
    if r < 0.80: return rng.choice(['OBJ%d' % j for j in range(5)]) + ' ' + n_arg()
    if r < 0.86: return rng.choice(['F%d' % j for j in range(6)])
    if r < 0.90: return rng.choice(['F0 (a)', 'F1', '(F2) (b)', 'f (OBJ1)', 'OBJ0 (1)'])
    return rng.choice(['"s"', "'c'", '1.5', 'a->b', 'x ? y : 1', '{ a ; }'])

macros = {}   # name -> list of parameter classes

def body_item(name, params, earlier):
    ns = [p for p, c in params if c == 'N']
    r = rng.random()
    if r < 0.25 and params: return rng.choice(params)[0]
    if r < 0.33 and ns:
        return 'F ## ' + rng.choice(ns)                                         # with a digit: a macro of the system, maybe one being expanded
    if r < 0.38 and earlier and [p for p, c in params if c == 'A']:
        return rng.choice(earlier) + ' ' + rng.choice([p for p, c in params if c == 'A'])   # its parenthesis is the argument's
    if r < 0.50 and ns:
        left = rng.choice(ns + plain_names + ['OBJ1', '__'])
        right = rng.choice(ns + suffixes)
        text = left + ' ## ' + right
        if rng.random() < 0.25: text += ' ## ' + rng.choice(ns + ['z'])
        return text
    if r < 0.75 and earlier:
        callee = rng.choice(earlier)
        args = []
        for c in macros[callee]:
            if c == 'V':
                args.append(', '.join(rng.choice([p for p, _ in params] + plain_names) for _ in range(rng.randrange(0, 3))))
            elif c == 'N':
                pick = rng.random()
                if pick < 0.6 and ns: args.append(rng.choice(ns))
                elif pick < 0.75 and ns: args.append(rng.choice(plain_names[:5]) + ' ## ' + rng.choice(ns))
                elif pick < 0.85 and ns and len(earlier) > 1:
                    inner = rng.choice([e for e in earlier if all(k == 'N' for k in macros[e])] or [None])
                    args.append(inner + '(' + ', '.join(rng.choice(ns) for _ in macros[inner]) + ')' if inner else rng.choice(ns))
                else: args.append(rng.choice(plain_names) if rng.random() < 0.7 else n_arg())
            else:
                pick = rng.random()
                if pick < 0.6 and params: args.append(rng.choice(params)[0])
                else: args.append(a_arg(2))
        return callee + rng.choice(['', ' ']) + '(' + ', '.join(args) + ')'
    if r < 0.82: return rng.choice(['OBJ%d' % j for j in range(5)])
    if r < 0.86: return name                                                   # itself: painted
    if r < 0.90 and params: return '#' + rng.choice(params)[0]
    if r < 0.93: return rng.choice(['F%d' % j for j in range(6)])               # a function-like macro's name, maybe before a parameter
    return rng.choice(['int', 'extern', '(', ')', ';', '+', ',', '*', 'q'])

def define(k, earlier):
    name = 'F%d' % k
    params = [('p%d' % i, 'N' if rng.random() < 0.6 else 'A') for i in range(rng.randrange(1, 5))]
    variadic = rng.random() < 0.15
    macros[name] = [c for _, c in params] + (['V'] if variadic else [])
    items = [body_item(name, params + ([('__VA_ARGS__', 'A')] if variadic else []), earlier) for _ in range(rng.randrange(1, 6))]
    return '#define %s(%s) %s' % (name, ', '.join([p for p, _ in params] + (['...'] if variadic else [])), ' '.join(items))

def use(depth=0):
    name = rng.choice(list(macros))
    args = [n_arg() if c == 'N' else a_arg(depth) if c == 'A' else ', '.join(a_arg(depth) for _ in range(rng.randrange(0, 4))) for c in macros[name]]
    return name + rng.choice(['', ' ', ' /* c */ ']) + '(' + rng.choice(['', ' ']).join([', '.join(args)]) + ')'

def change():
    r = rng.random()
    if r < 0.45:
        k = rng.randrange(5)
        return ['#undef OBJ%d' % k] + ([] if rng.random() < 0.2 else ['#define OBJ%d %s' % (k, object_body(k))])
    if r < 0.60:
        # a name a ## may have made
        name = made_name()
        if name[0] == 'F' or name[0] == 'O': return []
        return ['#undef ' + name] + ([] if rng.random() < 0.3 else ['#define %s %s' % (name, made_body(name))])
    if r < 0.78:
        # a plain name an argument or a body may hold
        name = rng.choice(plain_names)
        return ['#undef ' + name] + ([] if rng.random() < 0.3 else ['#define %s %s' % (name, rng.choice(['', 'q', 'q r', 'OBJ2', name, 'b', 'x']))])
    if r < 0.85:
        name = rng.choice(plain_names)
        return ['#undef ' + name, '#define %s(u) <u>' % name]
    k = rng.randrange(6)
    name = 'F%d' % k
    if name not in macros: return []
    earlier = [m for m in macros if m != name and int(m[1:]) < k]
    return ['#undef ' + name, define(k, earlier)]

sys_opts = ['--predefines', '/home/user/work/front/predefines-host.h']
tally = {}; reasons = {}
for n in range(count):
    macros.clear()
    lines = ['#define OBJ%d %s' % (k, object_body(k)) for k in range(5)]
    for k in range(rng.randrange(2, 7)):
        lines.append(define(k, list(macros)))
    for k in range(rng.randrange(0, 6)):
        name = made_name()
        if name[0] != 'F' and name[0] != 'O' and ('#define %s ' % name) not in '\n'.join(lines):
            lines.append('#define %s %s' % (name, made_body(name)))
    for step in range(rng.randrange(3, 9)):
        if rng.random() < 0.3: lines += change()
        u = use()
        lines.append('int v%d = %s;' % (step, u))
        if rng.random() < 0.7: lines.append('int w%d = %s;' % (step, u))
    lines.append('const char* s = "end";')
    path = 'fuzz/p%s%d_%d.c' % (os.environ.get('TAG', ''), seed, n)
    open(path, 'w').write('\n'.join(lines) + '\n')
    r = subprocess.run(['python3', 'oracle.py', 'check', '--quiet', '--'] + sys_opts + [path], capture_output=True, text=True)
    tally[r.returncode] = tally.get(r.returncode, 0) + 1
    if r.returncode == 2:
        why = r.stdout.strip().split('bail: ')[-1][:60]
        reasons[why] = reasons.get(why, 0) + 1
    if r.returncode in (1, 4) or r.returncode > 4 or r.returncode < 0:
        print('FAIL', r.returncode, path, r.stdout.strip()[:300], r.stderr.strip()[:300])
    else:
        os.remove(path)
print(sorted(reasons.items(), key=lambda x: -x[1])[:6])
print('seed', seed, 'tally (0 same, 2 bail, 3 both refuse):', sorted(tally.items()))
