import sys, itertools, random
seed=int(sys.argv[1]); shard=int(sys.argv[2]); shards=int(sys.argv[3])
rnd=random.Random(seed)
o=[]
w=o.append
w('''#include <stdio.h>
#define AI inline __attribute__((always_inline))
struct S { char f[5]; };
union U { char f[6]; };
enum E { EA = 100, EB = 200 };
typedef short T;
int v = 7;
int gg = 11;
int xx(int x) { return x * 3; }
static int arr[64];
''')
# bodies: all take int, return int; small results
bodies={
'b_while':'{ int n = 0; while (n < x) { n++; } return n; }',
'b_block':'{ { x++; } return x; }',
'b_deep':'{ int r = 0; { { { r = x; } r++; } } return r; }',
'b_ifelse':'{ int r; if (x > 2) { r = 1; } else { r = 2; } return r; }',
'b_for':'{ int r = 0; for (int i = 0; i < x; i++) { if (i == 2) continue; { r += i; } } return r; }',
'b_do':'{ do { x -= 2; } while (x > 1); return x & 7; }',
'b_early':'{ if (x > 2) { { return 3; } } return 1; }',
'b_early2':'{ for (int i = 0; ; i++) { if (i > x) { return i & 7; } } }',
'b_se':'{ return ({ int k = 0; while (k < x) { k++; } k; }); }',
'b_tagtop':'{ struct S { long q[9]; } s; union U { long q[4]; }; { s.q[1] = x; } return (int)s.q[1] + (int)sizeof(struct S) / 8 + (int)sizeof(union U) / 8; }',
'b_taginner':'{ int r = 0; { struct S { long q[3]; } s; s.q[2] = x; r = (int)s.q[2] + sizeof(struct S) / 8; } return r + sizeof(struct S); }',
'b_filetag':'{ int r = sizeof(struct S); { r += sizeof(union U); } return r + EA / 100; }',
'b_enum':'{ enum E { EA = 1, EB = 2 }; { enum E { EA = 3, EC }; x += EA + EC; } return x + EA + EB; }',
'b_typedef':'{ typedef long T; { typedef char T; x += sizeof(T); } return x + sizeof(T); }',
'b_filetype':'{ { x += sizeof(T); } return x + v + EB / 100; }',
'b_extern':'{ extern int gg; { extern int xx(int); x += xx(1); } return x + gg; }',
'b_nest1':'{ int r = 0; { r = b_while(x); } return r + b_block(x); }',
'b_nest2':'{ int r = 0; { struct S { long q[7]; }; r = b_while(x); { r += b_early(r); } r += sizeof(struct S) / 8; } return r + b_deep(x) + sizeof(struct S); }',
'b_nest3':'{ int r = 0; while (r < b_nest2(x) ) { r += b_tagtop(1) + b_se(2); } return r & 15; }',
'b_nestfor':'{ int r = 0; for (int i = b_block(0); i < b_early(x); i += b_block(0)) { r += b_nest1(i); } return r; }',
'b_cl':'{ struct { int a[2]; } k = { { x, 1 } }; { k = (__typeof__(k)){ { x + 1, 2 } }; } return k.a[0] + k.a[1]; }',
'b_void':'{ if (x) { ; } return x; }',
'b_vla':'{ int a[x + 1]; { char b[x + 2]; b[x] = 1; a[x] = b[x] + x; } return a[x]; }',
}
order=list(bodies)
for b in order:
    w(f'AI int {b}(int x) {bodies[b]}')
# declarations at a scope; id gives different sizes
def decls(d):
    return (f'struct S {{ long a; int b; char f[{d*8}]; }}; union U {{ char f[{d*8+40}]; struct {{ int p, q; }} m; }}; '
            f'enum E {{ EA = {d*10+1}, EB = {d*10+2} }}; typedef struct {{ int z[{d+3}]; }} T; int v = {d*100}; extern int xx(int); '
            f'struct S s{d} = {{ {d}, {d+50} }}; union U u{d}; u{d}.m.q = {d+60}; ' + (f'__attribute__((cleanup(done))) int c{d} = {d+70}; ' if seed>=100 else '') + (f'int vl{d}[(k & 3) + {d+2}]; vl{d}[1] = {d+80}; ' if seed>=200 else ''))
def check(d):
    # uses names at depth d
    return (f'{{ struct S* p = &s{d}; union U* q = &u{d}; enum E e = EB; H(p->b); H(q->m.q); H(sizeof(struct S)); H(sizeof(union U)); H(sizeof(T)); H(EA + EB + e); H(v); H(gg + xx(2)); }} ' + (f'H(c{d}); ' if seed>=100 else '') + (f'H(vl{d}[1] + sizeof(vl{d})); ' if seed>=200 else '') + f' '
            f'H(((struct S*)&s{d})->b); H(((union U*)&u{d})->m.q); ')
ctx={
'stmt':'n = {f}(k); H(n); {C}',
'void':'(void){f}(k); {C}',
'expr':'n += (n | 1) * ((k | 2) + {f}(k) * 3); H(n); {C}',
'if':'if ({f}(k)) {{ {C} }} {C}',
'ifbare':'if ({f}(k) > 1) n++; else n--; H(n); {C}',
'else':'if (k < 0) n = 1; else if ({f}(k) > 1) {{ {C} }} else {{ n = 9; {C} }} {C}',
'while':'int i = 0; while (i < 3 && {f}(i) < 1000) {{ {C} i++; }} {C}',
'do':'int i = 0; do {{ {C} i++; }} while ({f}(i) && i < 3); {C}',
'forinit':'for (int i = {f}(k); i < 40; i += 13) {{ {C} }} {C}',
'forcond':'for (int i = 0; i < 3 && {f}(i) >= 0; i++) {{ {C} }} {C}',
'forstep':'for (int i = 0; i < 9; i += 1 + ({f}(k) & 3)) {{ {C} }} {C}',
'fortag':'for (struct S {{ int a, b; }} s = {{ {f}(k) & 3, 2 }}; s.a < 9; s.a += 1 + ({f}(k) & 1)) {{ struct S t = s; H(t.a + sizeof(struct S)); H({f}(t.b)); }} {C}',
'switch':'switch ({f}(k) & 1) {{ case 0: {{ {C} }} break; default: H({f}(1)); {C} }} {C}',
'arg':'H(xx({f}(k) + xx({f}(1)))); {C}',
'argai':'H(b_block({f}(k)) + b_nest2({f}(k) & 3)); {C}',
'argsize':'H({f}(sizeof(struct S) & 3) + {f}(EA & 3) + {f}(v & 1)); {C}',
'se':'H(({{ struct S {{ char c[19]; }}; int m = {f}(k); H(sizeof(struct S)); {{ m += {f}(1); }} H(sizeof(struct S)); m; }})); {C}',
'argse':'H({f}(({{ struct S {{ char c[17]; }}; while (k > 100) {{ k--; }} (int)(sizeof(struct S) & 3) + {f}(1); }}))); {C}',
'tern':'H(k > 1 ? {f}(k) : {f}(k + 1)); H({f}(k) ? sizeof(struct S) : sizeof(union U)); {C}',
'land':'H(k && {f}(k) && sizeof(struct S)); H(!k || {f}(k)); {C}',
'index':'arr[{f}(k) & 63] = sizeof(struct S); H(arr[{f}(k) & 63]); {C}',
'init':'struct S s = {{ {f}(k), sizeof(struct S) }}; H(s.a + s.b); struct S w[2] = {{ [1] = {{ .b = {f}(k), .a = EA }} }}; H(w[1].b + w[1].a); {C}',
'complit':'H((struct S){{ .a = {f}(k), .b = EB }}.b); H(((struct S){{ 1, {f}(k) }}).b); {C}',
'comma':'H(({f}(k), sizeof(struct S))); {C}',
'block':'{{ struct S {{ short c[{D}]; }}; n = {f}(k); H(sizeof(struct S)); }} {C}',
'vla':'{{ struct S* w[({f}(k) & 3) + 1]; w[0] = &s{D}; H(w[0]->b + sizeof(*w[0])); H({f}(k)); H(w[0]->b); }} {C}',
'label':'n = 0; again{U}: n++; H({f}(n)); {C} if (n < 3) goto again{U}; {C}',
'seg':'int i = 0; for (;;) {{ struct S {{ char c[11]; }}; if ({f}(i) > 1000 || i++ > 2) break; H(sizeof(struct S)); if ({f}(i) & 1) continue; H(sizeof(struct S)); }} {C}',
'twice':'H({f}(k) * 5 + {f}(k + 1)); H({f}(k) - {f}(2)); {C}',
}
w('static unsigned long h; static int nh; extern int verbose;')
w('static void H(long x) { h = h * 1000003u + (unsigned long)x; nh++; if (verbose) printf("  %d: %ld\\n", nh, x); }')
w('static void done(int* p) { H(*p + 5000); }')
fns=[]
uid=0
def scope(d, D, inner):
    # opens scopes 1..D (function body is depth 1), inner at depth D
    s=decls(d)
    if d==D: s+=inner
    else:
        opener=rnd.choice(['{ ','if (k >= 0) { ','for (int j = 0; j < 1; j++) { ','do { ','while (go{d}--) { ','switch (k) { default: { ','n += ({ '][:7 if seed<100 else 5])
        closer={'do { ':'} while (0); ','switch (k) { default: { ':'} } ','n += ({ ':'1; }); '}.get(opener,'} ')
        opener=opener.replace('{d}',str(d))
        if opener.startswith('while'): s+=f'int go{d} = 1; '
        s+=opener+scope(d+1,D,inner)+check(d+1)+closer
        s+=check(d)
    return s
for c in ctx:
    for b in order:
        for D in (1,2,3):
            uid+=1
            if uid % shards != shard: continue
            inner=ctx[c].format(f=b,C=check(D),D=D,U=uid)
            name=f'f{uid}_{c}_{b}_{D}'
            fns.append(name)
            w(f'__attribute__((noinline)) int {name}(int k) {{ int n = 1; (void)n; '+scope(1,D,inner)+'return (int)h; }')
w('int verbose; int main(int argc, char** argv) { int only = 0; if (argc > 1) sscanf(argv[1], "%d", &only), verbose = 1;')
for i,n in enumerate(fns):
    w(f'if (!only || only == {i+1}) {{ h = 0; nh = 0; {n}(2); {n}(0); printf("{n} %lx %d\\n", h, nh); }}')
w('return 0; }')
print('\n'.join(o))
