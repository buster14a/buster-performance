#!/usr/bin/env python3
# Random units whose macros are used inside other macros (object-like ones inside function-like and object-like ones,
# as the RAD Debugger's rd_regs_lit_init_top inside rd_cmd), with definitions, #undef, push_macro/pop_macro and X-macro
# redefinitions between the uses, compiled by two builds: the status, what is printed, the tape path's reason for
# leaving and the object must be the same, plain, with -w and with -w -g. (#3743: kept expansions made for macros the
# engine met, and the epoch's cached names cleared when it ends.)
# Usage: kept_fuzz.py BASE HEAD SEED COUNT
import hashlib, os, random, subprocess, sys

base, head, seed, count = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
work = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'work-%d' % seed)
os.makedirs(work, exist_ok=True)

def unit(r):
    objects = ['O%d' % i for i in range(r.randint(2, 6))]      # object-like
    functions = ['F%d' % i for i in range(r.randint(2, 5))]    # function-like, of arity 0 to 2
    arity = {f: r.choice([0, 1, 1, 2]) for f in functions}
    lines = ['long run(long v)', '{', '    long s = v;']
    defined = {}
    def obj_body(n):
        items = []
        for _ in range(r.randint(1, 5)):
            pick = r.random()
            others = [o for o in objects if o < n]
            if pick < 0.35 and others:
                items.append(r.choice(others))
            elif pick < 0.55:
                items.append(r.choice(['X(%d)' % r.randint(1, 9), 'Y', 'Z(1, 2)']))
            else:
                items.append(str(r.randint(0, 20)))
        return '(' + ' + '.join(items) + ')'
    def fn_body(f):
        params = ['a%d' % k for k in range(arity[f])]
        items = []
        for _ in range(r.randint(1, 5)):
            pick = r.random()
            if pick < 0.4:
                items.append(r.choice(objects))
            elif pick < 0.6 and params:
                items.append('(' + r.choice(params) + ')')
            elif pick < 0.7:
                items.append(r.choice(['X(3)', 'Y']))
            else:
                items.append(str(r.randint(0, 9)))
        return '%s(%s) (%s)' % (f, ', '.join(params), ' + '.join(items))
    def x_def():
        return r.choice(['#define X(a) (a)', '#define X(a) ((a) * 2)', '#define X(a) 0', '#define X(a) (a + Y)'])
    def y_def():
        return r.choice(['#define Y 1', '#define Y 7', '#define Y (3 + 2)'])
    events = []
    # Everything defined once first (the helpers first), in an order objects may refer down.
    events.append(x_def())
    events.append(y_def())
    events.append('#define Z(a, b) ((a) - (b))')
    for o in objects:
        events.append('#define %s %s' % (o, obj_body(o)))
        defined[o] = True
    for f in functions:
        events.append('#define ' + fn_body(f))
    for _ in range(r.randint(10, 40)):
        pick = r.random()
        if pick < 0.5:
            # A use: an object-like macro alone, or a function-like one whose body holds them.
            if r.random() < 0.4:
                u = r.choice(objects)
            else:
                f = r.choice(functions)
                # (An argument that invokes a function-like macro sends the use to the engine, as rd_cmd's are.)
                u = '%s(%s)' % (f, ', '.join(r.choice(['1', '2', r.choice(objects), 'v', 'X(2)', 'Z(v, 1)', 'X(%s)' % r.choice(objects)]) for _ in range(arity[f])))
            events.append('    s = s * 3 + (long)(%s);' % u)
        elif pick < 0.62:
            events.append('#undef X')
            events.append(x_def())
        elif pick < 0.7:
            events.append('#undef Y')
            events.append(y_def())
        elif pick < 0.8:
            o = r.choice(objects)
            events.append('#undef ' + o)
            events.append('#define %s %s' % (o, obj_body(o)))
        elif pick < 0.86:
            o = r.choice(objects)
            events.append('#pragma push_macro("%s")' % o)
            events.append('#undef ' + o)
            events.append('#define %s %d' % (o, r.randint(0, 9)))
            events.append('    s = s * 3 + (long)(%s);' % r.choice(objects))
            events.append('#pragma pop_macro("%s")' % o)
        elif pick < 0.92:
            f = r.choice(functions)
            events.append('#undef ' + f)
            events.append('#define ' + fn_body(f))
        else:
            # A name the macros hold as a plain token becomes a macro, and stops being one.
            events.append('#define plain_name 4')
            events.append('    s = s * 3 + (long)(%s);' % r.choice(objects))
            events.append('#undef plain_name')
    lines += events
    lines += ['    return s;', '}']
    prelude = 'static long plain_name = 11;\n'
    return prelude + '\n'.join(lines) + '\n'

def compile_once(compiler, src, obj, extra):
    bails = obj + '.bails'
    for path in (obj, bails):
        if os.path.exists(path):
            os.remove(path)
    env = dict(os.environ, BUSTER_TEST_TAPE_BAILS=bails)
    p = subprocess.run([compiler, '--tape', '-c', '-O0'] + extra + [src, '-o', obj], capture_output=True, env=env, cwd=work, timeout=60)
    digest = hashlib.sha256(open(obj, 'rb').read()).hexdigest() if p.returncode == 0 and os.path.exists(obj) else '-'
    bail = open(bails).read().split('\t')[0].strip() if os.path.exists(bails) else ''
    return (p.returncode, p.stderr.decode('latin-1').replace(obj, 'OBJ'), digest, bail)

r = random.Random(seed)
diffs = taken = 0
reasons = {}
for k in range(count):
    src = os.path.join(work, 'u%d.c' % k)
    open(src, 'w').write(unit(r))
    for extra in ([], ['-w'], ['-w', '-g']):
        a = compile_once(base, src, os.path.join(work, 'a.o'), extra)
        b = compile_once(head, src, os.path.join(work, 'b.o'), extra)
        if a != b:
            diffs += 1
            print('DIFF', src, extra, a[0], a[3], '|', b[0], b[3], flush=True)
            os.rename(src, src + '.diff')
            break
        if extra == ['-w']:
            if a[0] == 0 and not a[3]:
                taken += 1
            else:
                reasons[a[3]] = reasons.get(a[3], 0) + 1
    if os.path.exists(src):
        os.remove(src)
print('seed %d: %d units, %d differences, %d taken by the tape path under -w' % (seed, count, diffs, taken))
for reason, c in sorted(reasons.items(), key=lambda x: -x[1])[:8]:
    print('  %5d  %s' % (c, reason))
