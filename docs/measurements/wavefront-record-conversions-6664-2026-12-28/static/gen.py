# Static objects initialized by compound literals: destination type x literal type x place, against clang.
import itertools
P='''typedef struct A { int a, b; } A; typedef struct B { int c, d; } B; typedef struct C { long x[4]; } C; typedef union U { int i; } U; typedef union V { int i; long l; } V;
typedef struct { int a, b; } T; typedef struct { char at[3]; } B3; typedef struct N { A a; int k; } N; typedef struct E {} E;
typedef int V4 __attribute__((vector_size(16))); typedef float F4 __attribute__((vector_size(16))); typedef const A CA; typedef __typeof__(A) TA; typedef _Complex double Z;
typedef A A2[2]; typedef A AO[]; typedef int I2[2]; typedef int I3[3]; typedef int IO[]; typedef long L2[2]; typedef char C4[4]; typedef unsigned UI2[2]; typedef const int CI2[2]; typedef struct AT { _Atomic A m; } AT; typedef int I22[2][2]; typedef B B2[2];
'''
T=['A','B','C','U','V','T','B3','N','E','V4','F4','CA','TA','Z','A2','AO','I2','I3','IO','L2','C4','UI2','CI2','I22','B2','_Atomic A','_Atomic B3','AT','int','long','char*']
SC=('int','long','char*','Z','E')
def lit(s): return f'({s}){{ }}' if s=='E' else f'({s}){{ {{ 1 }} }}' if s in('N','A2','AO','I22','B2','AT') else f'({s}){{ 0 }}' if s=='char*' else f'({s}){{ 1 }}'
F={
 'file':'{D} o = {L};', 'local':'void f(void) {{ static {D} o = {L}; (void)&o; }}', 'paren':'{D} o = ({L});', 'inline':'static inline int f(void) {{ static {D} o = {L}; return sizeof o; }} int g(void) {{ return f(); }}',
 'member':'struct {{ {D} m; int k; }} o = {{ {L}, 7 }};', 'member_dot':'struct {{ int k; {D} m; int n; }} o = {{ .m = {L}, 7 }};', 'member_paren':'struct {{ {D} m; int k; }} o = {{ ({L}), 7 }};',
 'element':'{D} o[3] = {{ {L}, {L} }};', 'element_at':'{D} o[3] = {{ [1] = {L} }};', 'braced':'{D} o = {{ {L} }};', 'nested':'struct {{ struct {{ int j; {D} m; }} n[2]; int k; }} o = {{ {{ {{ 1, {L} }} }}, 9 }};',
}
OPEN=('AO','IO'); n=0
with open('index.txt','w') as ix:
    for form,t in F.items():
        for d,s in itertools.product(T,T):
            if d in OPEN and form not in('file','local','paren','inline'): continue
            open(f'c{n}.c','w').write(P+t.format(D=d,L=lit(s))+'\n'); ix.write(f'{n}\t{form}\t{s}\t{d}\n'); n+=1
print(n)
