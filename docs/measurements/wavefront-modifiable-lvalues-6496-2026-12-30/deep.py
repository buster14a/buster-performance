import subprocess,sys,os,time
S=os.environ['S']; D=S+'/'+sys.argv[1]
def rc(c,f):
    t=time.time()
    r=subprocess.run([*c,'-w','-c',f,'-o','u.o'],capture_output=True,text=True); return (min(1,r.returncode), round(time.time()-t,2))
def chain(n,const,arr=False,two=False,store='a = b;'):
    l=['struct S0 { %sint x; };'%('const ' if const else '')]
    for i in range(1,n): l.append(f'struct S{i} {{ int k; struct S{i-1} m{"[2]" if arr else ""}; {"struct S%d o;"%(i-1) if two and i<26 else ""} }};')
    l.append(f'struct C {{ const int unrelated; }}; void f(struct S{n-1} *p, struct S{n-1} *q) {{ {store} }}')
    return '\n'.join(l)
def inline(n,const): return 'struct C { const int u; }; struct T { int k; '+'struct { int k; '*n+('const ' if const else '')+'int x; '+''.join(f'}} m{i}; ' for i in range(n))+'}; void f(struct T *p, struct T *q) { *p = *q; }'
def rev(n,const): # outer tags declared first
    return ' '.join(f'struct S{i};' for i in reversed(range(n)))+'\n'+chain(n,const,store='*p = *q;')
bad=0; k=0
for n in (1,2,3,62,63,64,65,66,100,200,400,3000):
    for const in (0,1):
        T={'chain':chain(n,const,store='*p = *q;'),'rev':rev(n,const)}
        if n<=30 or n in (63,64,65): T['arr']=chain(min(n,24),const,arr=True,store='*p = *q;')
        if n<=200: T['two']=chain(min(n,28),const,two=True,store='*p = *q;')
        if n<=100: T['inline']=inline(n,const)
        for t,u in T.items():
            open('u.c','w').write(u); v=[rc(c,'u.c') for c in (['clang'],[D+'/buster-cc'],[D+'/buster-opt','-O2'])]; k+=1
            if len({x[0] for x in v})>1 or v[0][0]!=const or max(x[1] for x in v[1:])>.5: bad+=1; print(t,n,const,v, subprocess.run([D+'/buster-cc','-w','-c','u.c','-o','u.o'],capture_output=True,text=True).stderr[:120])
print(k,'units',bad,'differ')
