# Each form of a conversion between records, with a source type and a destination type: clang's verdict against ours.
P='''typedef struct A { int a, b; } A; typedef struct B { int c, d; } B; typedef struct C { long x[4]; } C; typedef union U { int i; } U; typedef union V { int i; long l; } V;
typedef struct { int a, b; } T; typedef struct { int a, b; } T2; typedef struct { char at[3]; } B3; typedef struct { long a, b, c; } L3; typedef struct E {} E; typedef struct E2 {} E2;
typedef int V4 __attribute__((vector_size(16))); typedef float F4 __attribute__((vector_size(16))); typedef const A CA; typedef volatile A VA; typedef __typeof__(A) TA; typedef _Complex double Z;
int take(); int n;
'''
FORMS={
 'init': 'void f({S} s) {{ {D} d = s; (void)&d; }}',
 'init_deref': 'void f({S}* s) {{ {D} d = *s; (void)&d; }}',
 'assign': 'void f({S} s, {W}* d) {{ *d = s; }}',
 'assign_deref': 'void f({S}* s, {W}* d) {{ *d = *s; }}',
 'assign_local': 'void f({S}* s) {{ {W} d; d = *s; (void)&d; }}',
 'assign_member': 'struct H {{ int k; {W} m; }}; void f({S}* s, struct H* h) {{ h->m = *s; }}',
 'assign_element': 'void f({S}* s, {W}* d, int i) {{ d[i] = s[i]; }}',
 'assign_chain': 'void f({S}* s, {W}* d, {W}* e) {{ *e = *d = *s; }}',
 'assign_call': '{S} g(void); void f({W}* d) {{ *d = g(); }}',
 'assign_literal': 'void f({W}* d) {{ *d = ({S}){{ 0 }}; }}',
 'assign_comma': 'void f({S}* s, {W}* d) {{ *d = (n++, *s); }}',
 'assign_cond': 'void f({S}* s, {W}* d, int c) {{ *d = c ? *s : s[1]; }}',
 'assign_stmt': 'void f({S}* s, {W}* d) {{ *d = ({{ *s; }}); }}',
 'return': '{D} f({S} s) {{ return s; }}',
 'return_deref': '{D} f({S}* s) {{ return *s; }}',
 'arg': 'void g({D} d); void f({S} s) {{ g(s); }}',
 'arg_deref': 'void g(int, {D} d); void f({S}* s) {{ g(1, *s); }}',
 'arg_pointer': 'void f({S}* s, void (*g)({D})) {{ g(*s); }}',
 'arg_later': 'void g(long, long, long, long, long, long, long, {D} d); void f({S}* s) {{ g(1, 2, 3, 4, 5, 6, 7, *s); }}',
 'member': 'void f({S} s) {{ struct {{ {D} m; int k; }} h = {{ .m = s }}; (void)&h; }}',
 'member_plain': 'void f({S} s) {{ struct {{ {D} m; int k; }} h = {{ s, 1 }}; (void)&h; }}',
 'element': 'void f({S} s) {{ {D} h[2] = {{ [1] = s }}; (void)&h; }}',
 'literal_member': 'void g(void*); void f({S} s) {{ struct K {{ {D} m; int k; }}; g(&(struct K){{ .m = s }}); }}',
 'cond_left': 'void f(int t, {S}* s, {D}* d) {{ (void)(t ? *s : *d); }}',
 'cond_right': 'void f(int t, {S}* s, {D}* d) {{ (void)(t ? *d : *s); }}',
 'static_init': 'void f(void) {{ static {D} d = ({S}){{ 0 }}; (void)&d; }}',
 'file_init': '{D} d = ({S}){{ 0 }};',
 'sizeof_assign': 'int f({S}* s, {W}* d) {{ return sizeof(*d = *s); }}',
 'sizeof_cond': 'int f(int t, {S}* s, {D}* d) {{ return sizeof(t ? *s : *d); }}',
 'dead_assign': 'void f({S}* s, {W}* d) {{ if (0) *d = *s; }}',
 'dead_arg': 'void g({D} d); int f({S}* s) {{ return 0 && (g(*s), 1); }}',
 'inline_arg': 'static inline {D} g({D} d) {{ return d; }} void f({S}* s) {{ (void)g(*s); }}',
 'inline_return': 'static inline {D} g({S}* s) {{ return *s; }} void f({S}* s) {{ (void)g(s); }}',
 'for_init': 'void f({S} s) {{ for ({D} d = s; n; ) (void)&d; }}',
}
T=['A','B','C','U','V','T','T2','B3','L3','E','E2','V4','F4','CA','VA','TA','Z','int','long','char*','A*','_Atomic A','_Atomic C','_Atomic B3']
plain={'CA':'A'}
import itertools,sys
n=0
with open('index.txt','w') as ix:
    for form,t in FORMS.items():
        for s,d in itertools.product(T,T):
            rec=lambda x: x not in ('int','long','char*','A*','Z','V4','F4')
            if not (rec(s) or rec(d)): continue
            if form in('static_init','file_init') and s in ('_Atomic A','_Atomic C','_Atomic B3'): continue
            w=plain.get(d,d)
            src=P+t.format(S=s,D=d,W=w)+'\n'
            open(f'c{n}.c','w').write(src); ix.write(f'{n}\t{form}\t{s}\t{d}\n'); n+=1
print(n)
