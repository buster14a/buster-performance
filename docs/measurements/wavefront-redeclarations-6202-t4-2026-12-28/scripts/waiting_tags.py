# The review's cases: a file tag first mentioned in an early member, a prototype-scope tag in a later function pointer, then the same spelling at file scope,
# within 64 tokens and across them; the converse; and a struct whose sizes and member types show which one each mention means.
import subprocess,sys,itertools
D=sys.argv[1:]
def filler(n): return ''.join(' int pad%d;'%i for i in range(n))
T=[]
for n in (0,5,20,21,22,40,64,70):
  for kind in ('struct','union'):
    o='union' if kind=='struct' else 'struct'
    for where,head in (('new',''),('visible','%s T;'%kind),('defined','%s T { char c[7]; };'%kind)):
        # an early member names A (new), the list declares T for itself, the later member means the file's T
        body='struct W { struct A *a;%s int (*f)(%s T *p, char (*q)[sizeof(%s T *)]); %s T *t; struct A *b; };'%(filler(n),kind,kind,kind)
        tail='' if where=='defined' else ' %s T { char c[7]; };'%kind
        use=' struct A { short s[3]; }; int size(struct W *w) { return sizeof *w->t * 100 + sizeof *w->a * 10 + sizeof *w->b; } _Static_assert(_Generic(((struct W *)0)->t, %s T *: 1, default: 0), "t"); _Static_assert(_Generic(((struct W *)0)->a, struct A *: 1, default: 0), "a");'%kind
        T.append((head+' '+body+tail+use,'size(0) == 766'))
        # what the list's T is: another type than the file's, unless the file had it
        same='1' if where!='new' else '0'
        T.append((head+' '+body+tail+use+' int kind(struct W *w) { return __builtin_types_compatible_p(__typeof__(w->f), int (*)(%s T *, char (*)[8])); }'%kind,'size(0) == 766 && kind(0) == %s'%same))
        # a call through the pointer inside of a held-back function
        T.append((head+' '+body+' static inline int held(struct W *w) { return sizeof w->f * 10 + (w->t == 0); } int g(void) { struct W w = { 0 }; return held(&w); }'+tail+use,'g() == 81 && size(0) == 766'))
        # a definition in the list
        T.append((head+' struct V { struct A *a;%s int (*f)(%s T { long l[4]; } *p); %s T *t; };'%(filler(n),kind,kind)+tail+' struct A { short s[3]; }; int size(struct V *w) { return sizeof *w->t * 10 + sizeof *w->a; }','size(0) == 76'))
def run(c): return subprocess.run(c,capture_output=True,text=True)
bad={}; nc=0
for i,(t,c) in enumerate(T):
    open('u.c','w').write(t+' int printf(const char *, ...); int main(void) { printf("%d\\n", '+c.replace(' == ',' == ')+'); return 0; }\n')
    cl=run(['clang','-w','u.c','-o','u.cl']); want=run(['./u.cl']).stdout if cl.returncode==0 else None
    gc=run(['gcc','-w','-fsyntax-only','u.c']).returncode
    if want is None or gc: nc+=1; print('clang/gcc refuse',i,cl.stderr[:150].replace('\n',' ')) if nc<3 else 0; continue
    if want!='1\n': print('expectation wrong',i,want.strip(),t[:200],c)
    for d in D:
        for x in (['buster-cc'],['buster-opt','--wf-opt','-O2']):
            q=run([d+'/'+x[0]]+x[1:]+['-w','-c','u.c','-o','u.o']); r=q.stderr.split('\n')[0] if q.returncode else (run(['clang','u.o','-o','u.x']) and run(['./u.x']).stdout)
            if r!=want: bad.setdefault((d,x[0]),[]).append((i,r,t[:330]))
print(len(T),'units,',nc,'refused by clang or gcc')
for d in D:
    for x in ('buster-cc','buster-opt'):
        b=bad.get((d,x),[]); print(d,x,'bad',len(b)); [print('   ',y) for y in b[:3]]
