# again.py CC [CLANG] [SEED/COUNT]: pairs of declarations of one name, spread over two headers and the file's own text.
# Each file compiled in a batch, behind files that use the headers, has to give what it gives alone: exit code, messages and object.
import os, random, re, subprocess, sys, shutil, collections
from multiprocessing import Pool
cc, clang = sys.argv[1], sys.argv[2]
P = 'typedef int I;\ntypedef int FT(int);\nstruct S { int a; };\nstruct U;\n'
forms = '''extern int N;|int N;|int N = 1;|static int N;|static int N = 2;|extern long N;|extern int N[];|extern int N[4];|int N[] = {1, 2};|extern const int N;
extern _Thread_local int N;|extern struct S N;|extern struct U N;|extern I N;|extern int N[2], other;|int N __attribute__((weak));|extern int N __asm__("named");
int N(int);|int N();|int N(void);|long N(int);|int N(int a) { return a; }|static int N(int);|static inline int N(int a) { return a; }|inline int N(int a) { return a + 1; }
extern inline int N(int a) { return a; }|FT N;|extern FT N;|int N(const int);|int N(I x);|int N(struct S*);|int N(struct U*);|int N(struct W*);|int N(enum { Z = 1 } x);
int N(a) int a; { return a; }|int N(short);|int N(a) short a; { return a; }|int N(int, ...);|int N(int (*)[]);|int N(int (*)[3]);|static int N(int a) { return a; }
extern inline __attribute__((gnu_inline)) int N(int a) { return a; }|int N(int) __attribute__((noreturn));|static inline int N(int);|int N() { return 1; }|int N(int) __attribute__((weak));
typedef int N;|typedef long N;|typedef I N;|typedef struct S N;|typedef int N[];|typedef int N[3];|typedef FT N;|enum { N = 1 };|enum { N = 2 };|enum e1 { N };
struct N;|struct N { int a; };|struct N { long b; };|union N;|union N { int a; };|enum N { NA };|enum N { NB };|typedef struct N NT;|extern struct N nv;|int nf(struct N*);|int nf(struct N { int z; } *p);
int g9(int N);|struct S9 { int N; };|int g9(struct S (*N)(I));|enum { M9 = sizeof(struct N*) };|int g9(enum { N } x) { return 0; }'''.replace('\n', '|').split('|')
uses = ['int use(void) { return sizeof(N); }', 'const void* use(void) { return (const void*)&N; }', 'int use(void) { return N(1); }', 'struct N* use(void) { return 0; }', 'int use(void) { return sizeof(struct N); }', 'N* use(void) { return 0; }']
def pair(t):
    i, j = t
    a, b = forms[i], forms[j]
    r = random.Random(i * 1000 + j + int(os.environ.get('SEED', '0')) * 1000003)
    d = f'/dev/shm/again/{os.getpid()}'
    shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    def w(n, s):
        if n.endswith('.h'): s = f'#ifndef G_{n[0]}\n#define G_{n[0]}\n{s}#endif\n'
        open(f'{d}/{n}', 'w').write(s)
    w('p.h', P); needs = lambda t: '#include "p.h"\n' if re.search(r'\b(I|FT|S|U)\b', t) else ''
    w('a.h', needs(a) + a + '\n'); w('b.h', needs(b) + b + '\n'); w('n.h', '#include "a.h"\n#include "b.h"\n')
    ia, ib = '#include "a.h"\n', '#include "b.h"\n'
    w('u.h', 'extern int unrelated;\n'); w('w0.c', 'int w0;\n'); w('wu.c', '#include "u.h"\nint wu;\n')
    w('wa.c', ia + 'int wa;\n'); w('wb.c', ib + 'int wb;\n'); w('wn.c', '#include "n.h"\nint wn;\n')
    targets = {'a.h then b in the file': ia + b + '\n', 'a.h b.h': ia + ib, 'b in the file then a.h': '#include "p.h"\n' + b + '\n' + ia, 'nested': '#include "n.h"\n'}
    for k, u in enumerate(uses):
        targets[f'a.h b.h use {k}'] = ia + ib + u + '\n'
        targets[f'a.h b use {k}'] = ia + b + '\n' + u + '\n'
        targets[f'a.h use {k} b.h'] = ia + u + '\n' + ib
    run = lambda *f: subprocess.run([cc, '-w', '-c', *f], cwd=d, capture_output=True)
    def obj(n):
        try: r = open(f'{d}/{n}', 'rb').read(); os.unlink(f'{d}/{n}')
        except FileNotFoundError: r = None
        return r
    warm = [f for f in ('wa.c', 'wb.c') if run(f, '-o', 'one.o').returncode == 0]
    n = ok = 0; bad = []
    for name, text in targets.items():
        w('t.c', text + 'int t;\n'); obj('t.o')
        x = run('t.c', '-o', 't.o'); alone = (x.returncode, x.stderr, obj('t.o')); ok += x.returncode == 0
        orders = [warm + warm + ['t.c'], [x for x in warm for _ in (0, 1)] + ['t.c'], [x for x in warm[::-1] for _ in (0, 1)] + ['t.c']]
        for _ in range(3):
            pool = warm + ['w0.c', 'wu.c'] + (['t.c'] if x.returncode == 0 else [])
            orders.append([x2 for x2 in r.choices(pool, k=r.randint(2, 5)) for _ in range(r.randint(1, 3))] + ['t.c'])
        if x.returncode == 0: w('t0.c', text + 'int t0;\n'); w('t1.c', text + 'int t1;\n'); orders.append(['t0.c', 't1.c', 't.c']); orders.append(warm + ['t0.c', 't.c'])
        for o in orders:
            y = run(*o); n += 1
            if (y.returncode, y.stderr, obj('t.o')) != alone:
                valid = subprocess.run([clang, '-w', '-std=gnu17', '-fsyntax-only', 't.c'], cwd=d, capture_output=True).returncode == 0
                bad.append((a, b, name, o, valid, alone[0], alone[1][:90], y.returncode, y.stderr[:90]))
    return n, ok, bad
if __name__ == '__main__':
    shutil.rmtree('/dev/shm/again', ignore_errors=True)
    work = [(i, j) for i in range(len(forms)) for j in range(len(forms)) if (i * 31 + j) % int(os.environ.get("STEP", "1")) == 0]
    n = ok = 0; bad = []
    with Pool(4) as p:
        for a, b, c in p.imap_unordered(pair, work, 16): n += a; ok += b; bad += c
    print(len(forms), 'forms', len(work), 'pairs', n, 'batches', ok, 'files that compile', len(bad), 'different, of them valid for clang', sum(b[4] for b in bad))
    for b in bad[:12]: print(b)
    print(collections.Counter(b[2] for b in bad).most_common(8))
