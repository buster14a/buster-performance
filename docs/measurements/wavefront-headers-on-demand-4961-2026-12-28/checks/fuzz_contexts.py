#!/usr/bin/env python3
# fuzz_contexts.py CC SEED PROJECTS [FLAGS...]: random headers that use each other's names, and units that include them in random orders, so
# that a declaration that is valid behind one set of headers isn't behind another. Each unit must give the same exit status, messages and
# object in a batch, in two orders, as alone. CLANG names a clang: an object that differs counts only where it accepts the unit, since what
# comes of C that a compiler should have refused may depend on declarations that nothing names. Prints the seed of each project where one doesn't, and how many units were valid.
import os, random, re, shutil, subprocess, sys, tempfile
clang = os.environ.get('CLANG')
cc, seed, count, flags = os.path.abspath(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]), sys.argv[4:]
N = 5
def item(r, wild):
    n, m, k = r.randrange(N), r.randrange(N), r.randrange(N)
    t = lambda i: r.choice([f'T{i}', f'T{i}', 'int', f'struct s{i}', f'struct s{i}*'])
    plain = [f'typedef int T{n};', f'struct s{n} {{ int a; }};', f'struct s{n};', f'enum {{ E{n} = {n + 1} }};', f'extern int o{n};', f'int f{n}(void);',
             f'typedef struct s{n} T{n};']
    uses = [f'typedef struct s{m} T{n};', f'typedef T{m} T{n};', f'typedef T{m} T{n}[2];', f'typedef T{m}* T{n};', f'typedef int (*T{n})(T{m}, struct s{k}*);',
            f'typedef long T{n};', f'struct s{n} {{ T{m} m; struct s{k}* p; }};', f'struct s{n} {{ struct s{m} m; int a; }};', f'struct s{n} {{ int a : E{m}; }};',
            f'union s{n};', f'union s{n} {{ int a; T{m} b; }};', f'enum {{ E{n} = E{m} + 1 }};', f'enum e{n} {{ E{n}, F{n} = sizeof(T{m}) }};',
            f'struct s{n} {{ enum {{ E{m} = 2 }} e; }};', f'extern {t(m)} o{n};', f'extern {t(m)} o{n}[E{k}];', f'extern struct s{m} o{n}[2];',
            f'extern int o{n}[sizeof(T{m})];', f'extern int o{n}[sizeof(struct s{m})];', f'extern int o{n}[sizeof(o{m})];', f'extern __typeof__(o{m}) o{n};',
            f'extern __typeof__(((struct s{m}*)0)->a) o{n};', f'extern int o{n}[(int)(T{m})1];', f'extern int o{n}[(E{m} == 2) ? 1 : -1];',
            f'extern int o{n}[__builtin_offsetof(struct s{m}, a) + 1];', f'extern _Alignas(E{m}) int o{n};', f'extern _Alignas(T{m}) int o{n};',
            f'{t(m)} f{n}(T{k}, struct s{m}*);', f'long f{n}(int a, T{m} b);', f'int f{n}(int T{m});', f'int f{n}(int p[E{m}]);', f'int f{n}(int (*p)[sizeof(T{m})]);',
            f'static inline int f{n}(T{m}* p) {{ return p->a + f{k}(); }}', f'static inline int f{n}(void) {{ return E{m} + sizeof(o{k}); }}',
            f'_Static_assert(sizeof(T{m}) == 4, "T{m}");', f'extern int o{n}, *o{m}, f{k}(T{n});', f'extern _Atomic(T{m}) o{n};', f'extern T{m} const* const o{n};',
            f'typedef __typeof__(int[E{m}]) T{n};', f'extern T{m} f{n}(T{m});', f'typedef struct {{ T{m} x; }} T{n};', f'struct s{n} {{ int a; }} extern o{m};',
            f'extern int o{n}[sizeof(struct s{m} {{ int a; }})];', f'int f{n}(struct s{m} {{ int b; }}*);', f'int o{n};', f'int o{n} = E{m};']
    return r.choice(uses if r.random() < wild else plain)
def macro(r):
    # What strict modes check: another text for a macro that is there, which an #undef before it allows, and spacing doesn't matter to.
    i = r.randrange(3)
    text = r.choice(['0', '1', '1', ' 1', '1 /* c */', '(1 + 2)', '(1+2)', '( 1 + 2 )', '0x1', ''])
    return r.choice([f'#define M{i} {text}', f'#define M{i} {text}', f'#undef M{i}\n#define M{i} {text}', f'#undef M{i}', f'#ifndef M{i}\n#define M{i} {text}\n#endif',
                     f'#define F{i}(a) a', f'#define F{i}(a) (a)', f'#define F{i}(b) b', f'#define F{i}( a ) a', f'extern int m{i}[sizeof(F{i}(int[2]))];'])
def project(r):
    files, nh, wild, basics = {}, r.randint(3, 8), r.choice([0.2, 0.4, 0.6]), r.random() < 0.7
    for b in range(2 if basics else 0):
        text = ''.join(f'typedef int T{i};\n' if (i + b) % 2 else f'struct s{i} {{ int a; }};\n' for i in range(N)) + f'enum {{ E{b} = {b + 1}, E{b + 2} = {b + 3} }};\nextern int o{b};\n'
        files[f'b{b}.h'] = f'#ifndef B{b}\n#define B{b}\n{text}#endif\n'
    for h in range(nh):
        body = []
        for _ in range(r.randint(1, 5)):
            x = r.random()
            if x < 0.18 and h + 1 < nh: body.append(f'#include "h{r.randrange(h + 1, nh)}.h"')
            elif x < 0.24: body.append(f'#ifdef M{r.randrange(3)}\n{item(r, wild)}\n#endif')
            elif x < 0.34: body.append(macro(r))
            elif x < 0.36: body.append(f'#pragma pack(push, 1)\n{item(r, wild)}\n#pragma pack(pop)')
            elif x < 0.37: body.append('#pragma pack(1)')
            else: body.append(item(r, wild))
        text = '\n'.join(body) + '\n'
        files[f'h{h}.h'] = text if r.random() < 0.1 else f'#ifndef H{h}\n#define H{h}\n{text}#endif\n'
    nu = r.randint(5, 14)
    for u in range(nu):
        body = []
        if r.random() < 0.3: body.append(macro(r))
        body += [f'#include "b{b}.h"' for b in r.sample(range(2), 2) if basics and r.random() < 0.85]
        for h in r.sample(range(nh), r.randint(1, min(nh, 5))):
            if r.random() < 0.12: body.append(item(r, wild))
            if r.random() < 0.08: body.append(macro(r))
            body.append(f'#include "h{h}.h"')
        if r.random() < 0.1: body.append(item(r, wild))
        n, m = r.randrange(N), r.randrange(N)
        body.append(r.choice([f'int u{u};', f'int u{u};', f'int u{u}(void) {{ return 1; }}', f'int u{u} = sizeof(T{n});', f'int u{u}(void) {{ return E{n}; }}', f'extern struct s{n} o{m}; int u{u};']))
        files[f'u{u}.c'] = '\n'.join(body) + '\n'
    return files, nu
def chain(r):
    # Each name is declared once, and used by what follows: typedefs of typedefs of structs that are completed later, enumerators of
    # enumerators, objects by their type. The declarations go, in this order, into headers and into the units' own text.
    items, full, open_, consts, objects, alias = [], [], [], [], [], {}
    for i in range(r.randint(6, 18)):
        c = r.random()
        if c < 0.16: items.append(f'typedef struct s{i} T{i};'); open_.append(i); alias[i] = [i]
        elif c < 0.24 and open_: j = r.choice(open_); items.append(f'typedef T{r.choice(alias[j])} T{i};'); alias[j].append(i)
        elif c < 0.42 and open_: j = open_.pop(r.randrange(len(open_))); items.append(f'struct s{j} {{ int a; }};'); full += alias[j]
        elif c < 0.48: items.append(f'typedef int T{i};'); full.append(i)
        elif c < 0.54 and full: items.append(f'typedef T{r.choice(full)} T{i};'); full.append(i)
        elif c < 0.60: items.append(f'enum {{ E{i} = {i % 5 + 1} }};'); consts.append(i)
        elif c < 0.65 and consts: items.append(f'enum {{ E{i} = E{r.choice(consts)} }};'); consts.append(i)
        elif c < 0.70: items.append(f'extern int o{i};'); objects.append(i)
        else:
            u = [f'extern T{j} v{i}[2];' for j in full[-3:]] + [f'extern int v{i}[sizeof(T{j})];' for j in full[-3:]] + [f'struct q{i} {{ T{j} m; }}; extern struct q{i} v{i}[2];' for j in full[-2:]]
            u += [f'extern int v{i}[E{j}];' for j in consts[-3:]] + [f'extern __typeof__(o{j}) v{i};' for j in objects[-3:]] + [f'extern int v{i}[sizeof(o{j})];' for j in objects[-2:]]
            if u: items.append(r.choice(u))
    files, body, h = {}, [], 0
    while items:
        if r.random() < 0.15: body.append(items.pop(0)); continue
        n = r.randint(1, 3)
        text, items = items[:n], items[n:]
        if r.random() < 0.2 and items:
            files[f'i{h}.h'] = items.pop(0) + '\n'
            text.insert(r.randint(1, len(text)), f'#include "i{h}.h"')
            text += items[:1]; items = items[1:]
        files[f'h{h}.h'] = f'#ifndef H{h}\n#define H{h}\n' + '\n'.join(text) + '\n#endif\n'
        body.append(f'#include "h{h}.h"'); h += 1
    nu = r.randint(2, 4)
    for u in range(nu):
        files[f'u{u}.c'] = '\n'.join((body if u < 2 else change(r, body + [''], 0.5)) + [f'int u{u};']) + '\n'
    return files, nu
def accepts(d, u):
    return clang is None or subprocess.run([clang, '-w', *flags, '-fsyntax-only', f'{u}.c'], cwd=d, capture_output=True).returncode == 0
def compile_alone(d, u):
    q = subprocess.run([cc, '-w', *flags, '-c', f'{u}.c', '-o', 'one.o'], cwd=d, capture_output=True)
    o = open(f'{d}/one.o', 'rb').read() if q.returncode == 0 else b''
    if os.path.exists(f'{d}/one.o'): os.unlink(f'{d}/one.o')
    return q.returncode, q.stderr, o
def change(r, body, wild):
    # The unit with one line left out, two lines swapped, one twice, or a declaration in between.
    b = body[:]
    k = r.randrange(5)
    if k <= 1 and len(b) > 2: del b[r.randrange(len(b) - 1)]
    elif k == 2 and len(b) > 2:
        i = r.randrange(len(b) - 2); b[i], b[i + 1] = b[i + 1], b[i]
    elif k == 3: b.insert(r.randrange(len(b)), item(r, wild))
    else: b.insert(r.randrange(len(b)), r.choice(body[:-1] or body))
    return b
bad = compiled = total = skipped = 0
for p in range(count):
    r = random.Random(f'{seed}.{p}')
    files, nu = project(r) if p % 3 == 0 or os.environ.get('MACROS') else chain(r)
    d = tempfile.mkdtemp(prefix='fzc', dir='/dev/shm')
    for f, t in files.items(): open(f'{d}/{f}', 'w').write(t)
    lone = []
    for h in [f for f in files if f.endswith('.h')]:
        lone.append('l' + h[:-2])
        open(f'{d}/{lone[-1]}.c', 'w').write(f'#include "{h}"\nint l;\n')
    alone = {f'u{u}': compile_alone(d, f'u{u}') for u in range(nu)}
    alone.update({u: compile_alone(d, u) for u in lone})
    files.update({f'{u}.c': open(f'{d}/{u}.c').read() for u in lone})
    lone = [u for u in lone if alone[u][0] == 0]
    good = [u for u in alone if alone[u][0] == 0 and u not in lone]
    runs = [(None, good * 2)] if good else []
    runs += [(u, good) for u in alone if alone[u][0] != 0 and u[0] != 'l']
    for u in r.sample(good, min(len(good), 4)):
        body = files[f'{u}.c'].rstrip('\n').split('\n')
        for m in range(4 if p % 3 == 0 else 8):
            name = f'{u}_{m}'
            files[f'{name}.c'] = '\n'.join(change(r, body, 0.5)) + '\n'
            open(f'{d}/{name}.c', 'w').write(files[f'{name}.c'])
            alone[name] = compile_alone(d, name)
            runs.append((name, r.sample(good, min(len(good), 3)) + [u, u]))
    total += len(alone); compiled += sum(a[0] == 0 for a in alone.values())
    why = [f'{u} alone ends with {a[0]}' for u, a in alone.items() if a[0] not in (0, 1)]
    # A batch stops at a unit that fails, so that one comes last.
    for last, first in runs:
        order = first[:]
        r.shuffle(order)
        if lone and r.random() < 0.7:
            # Files with one header each, and the same ones in a row: often nothing waits in them.
            order = [u for u in r.choices(lone, k=r.randint(1, 4)) for _ in range(r.randint(1, 3))] + (order if r.random() < 0.5 else order[:1])
        own = ['l' + x[:-2] for x in re.findall(r'#include "([^"]+)"', files[f'{last}.c'])] if last is not None else []
        own = [u for u in own if u in lone]
        if own and r.random() < 0.5:
            # Each header of the last file alone, then all of them together.
            order = [u for u in own for _ in range(r.randint(1, 3))]
            if r.random() < 0.3: order = order[::-1]
        order += [] if last is None else [last]
        for u in set(order):
            if os.path.exists(f'{d}/{u}.o'): os.unlink(f'{d}/{u}.o')
        q = subprocess.run([cc, '-w', *flags, '-c'] + [f'{u}.c' for u in order], cwd=d, capture_output=True)
        want = (0, b'') if last is None else alone[last][:2]
        if (q.returncode, q.stderr) != want:
            why.append(f'order {order}: exit {q.returncode} {q.stderr[:160]!r}, alone {want[0]} {want[1][:160]!r}')
        else:
            differ = [u for u in sorted(set(order)) if alone[u][0] == 0 and open(f'{d}/{u}.o', 'rb').read() != alone[u][2]]
            real = [u for u in differ if accepts(d, u)]
            skipped += len(differ) - len(real)
            if real:
                why.append(f'order {order}: objects of {real} differ')
    if why:
        bad += 1
        print(f'project {seed}.{p}:', why[0], flush=True)
        if os.environ.get('KEEP'): shutil.copytree(d, f"{os.environ['KEEP']}/{seed}.{p}")
    shutil.rmtree(d)
print(f'{count} projects, {total} units, {compiled} compile, {skipped} other objects of what clang refuses: {bad} bad')
sys.exit(bad != 0)
