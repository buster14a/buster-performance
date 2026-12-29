# inits.py SEED SECONDS NEW [BASE] [-O2]: random types and initializers. NEW's values against clang's, and NEW's objects against BASE's
import re,random,subprocess,sys,tempfile,time,os,hashlib
ROWS=int(os.environ.get('ROWS','0'))
seed,secs,new=int(sys.argv[1]),float(sys.argv[2]),sys.argv[3]; base=sys.argv[4] if len(sys.argv)>4 and sys.argv[4]!='-O2' else None; opt='-O2' in sys.argv
R=random.Random(seed); T=tempfile.mkdtemp(prefix='inits-',dir='/dev/shm'); t0=time.time()
DN='buster-opt' if opt else 'buster-cc'; FL=['--wf-opt','-O2'] if opt else []
SC=['char','signed char','unsigned char','short','unsigned short','int','unsigned','long','unsigned long','_Bool','float','double','long double','__int128','int *','char *','enum E','_Atomic int']
W=[2,2,3,3,3,12,4,5,3,2,3,4,1,1,2,2,1,1]
recs=[]; names=0
def pick(p): return R.random()<p
def nm():
    global names; names+=1; return 'm%d'%names
def typ(d):
    k=R.random()
    if d<=0 or k<.45: return ('s',R.choices(SC,W)[0])
    if k<.53: return ('a',R.choice([2,3,4,5,8,12]),('s',R.choice(['char','char','unsigned char'])))
    if k<.72: return ('a',R.choice([1,2,2,3,4]),typ(d-1))
    if k<.75: return ('v',R.choice(['V4','F2','B8']))
    if k<.77: return ('c',R.choice(['_Complex double','_Complex float']))
    if recs and pick(.45): return ('r',R.randrange(len(recs)))
    return rec(d-1)
def rec(d,anon=False):
    u=pick(.22); n=R.choice([1,2,2,3,3,4,5]) if anon or not pick(.03) else 0; M=[]
    for _ in range(n):
        k=R.random()
        if _==0 and pick(.15): M.append((None,('s',R.choice(['int','char','short'])),R.choice([1,3,8])))
        if k<.12: M.append((nm(),('s',R.choice(['int','unsigned','unsigned char','long','_Bool'])),R.randint(1,7) if True else 0))
        elif k<.15 and not u: M.append((None,('s','int'),R.choice([0,3])))
        elif k<.30 and d>0:
            t=rec(d-1,True)
            if fields(t[1]): M.append((None,t,None))
        else: M.append((nm(),typ(d),None))
    M=[(a,t,(1 if t[1]=='_Bool' and w else w)) for a,t,w in M]
    recs.append((u,M,pick(.06))); return ('r',len(recs)-1)
DECL={}
def body(i):
    u,M,p=recs[i]; s='union' if u else 'struct'; return s,'{ '+' '.join((body2(t[1])+';' if a is None and w is None else dec(t,a or '')+(' : %d'%w if w is not None else '')+';') for a,t,w in M)+' }'+(' __attribute__((packed))' if p else '')
def body2(i): s,b=body(i); return s+' '+b
def dec(t,n):
    if t[0]=='a': return dec(t[2],n+'[%d]'%t[1])
    b={'s':t[1],'v':t[1],'c':t[1]}.get(t[0]) or 'R%d'%t[1]
    return b+' '+n
VEC={'V4':('int',4),'F2':('float',2),'B8':('signed char',8)}
def fields(i): # names with their types, those of anonymous members too
    out=[]
    for a,t,w in recs[i][1]:
        if a: out.append((a,t,w))
        elif w is None: out+=fields(t[1])
    return out
def parts(t): # positional subobjects
    if t[0]=='a': return [t[2]]*t[1]
    if t[0]=='v': return [('s',VEC[t[1]][0])]*VEC[t[1]][1]
    M=[(t2,w) for a,t2,w in recs[t[1]][1] if not (a is None and w is not None)]
    return ([m[0] for m in M[:1]] if recs[t[1]][0] else [m[0] for m in M])
def leaves(t,p,u=False):
    if t[0]=='s': return [(p,t[1],u)]
    if t[0]=='c': return [('__real__ '+p,'double',u),('__imag__ '+p,'double',u)]
    if t[0]=='v': return [('%s[%d]'%(p,i),VEC[t[1]][0],u) for i in range(VEC[t[1]][1])]
    if t[0]=='a': return [x for i in range(t[1]) for x in leaves(t[2],'%s[%d]'%(p,i),u)]
    return [x for a,t2,w in fields(t[1]) for x in leaves(t2,p+'.'+a,u or recs[t[1]][0] or has_u(t[1]))]
def has_u(i): return any(a is None and w is None and (recs[t[1]][0] or has_u(t[1])) for a,t,w in recs[i][1])
def num(st): return R.choice([str(R.randint(0,99)),str(R.randint(0,9)),str(R.randint(1,300)),'-%d'%R.randint(1,50),"'%s'"%R.choice('abcz'),'(%d)'%R.randint(0,9),'%d + %d'%(R.randint(0,9),R.randint(0,9)),'1 ? %d : 9'%R.randint(0,9),'K%d'%R.randint(1,3)]+([] if st else ['v','v + 1','add(v, %d)'%R.randint(0,9),'w * 2','(v, %d)'%R.randint(0,9),'({ int q = %d; q + 1; })'%R.randint(0,9)]*1))
INF=False
def val(s,st):
    if s=='_Atomic int': s='int'
    if s in('float','double','long double'): return R.choice([num(st),'%d.5'%R.randint(0,9),'-0.25f','0.0'])
    if INF and s in('int *','char *') : return R.choice(['0','&a[%d]'%R.randint(0,3),'a','a + 1'] if s=='int *' else ['0','"xy"','("q" "r")','&"abc"[1]'])
    if s=='int *': return R.choice(['0','&a[%d]'%R.randint(0,3),'a','a + 1','(int[]){ %s, 2 }'%num(st),'&(int){ %s }'%num(st),'(int *)0'])
    if s=='char *': return R.choice(['0','"xy"','("q" "r")','&"abc"[1]','(char[]){ "lit" }','(char *)"z"'])
    return num(st)
def lit(n): return '"%s"'%''.join(R.choice('abcdef') for _ in range(max(0,R.randint(0,n+1))))
def init(t,d,st,br=False):
    k=R.random()
    if t[0]=='s':
        if k<.05: return '{ %s }'%val(t[1],st)
        if k<.06: return '{ { %s } }'%val(t[1],st)
        if k<.075: return '{ }'
        if k<.08: return '{ %s, 5 }'%val(t[1],st)
        return val(t[1],st)
    if t[0]=='c': return '{ %s, %s }'%(val('double',st),val('double',st)) if k<.6 else '{ %s }'%val('double',st) if k<.7 else val('double',st)
    if t[0]=='a' and t[2][0]=='s' and t[2][1] in('char','unsigned char') and k<.45:
        s=lit(t[1]); return R.choice([s,s,'(%s)'%s,'{ %s }'%s,'{ (%s), }'%s,'%s "a"'%s if len(s)<t[1] else s])
    if t[0]!='a' and not br and k<.3 and d>0:
        n=dec(t,'').strip(); e=['(%s)%s'%(n,init(t,d-1,st,True)),'((%s)%s)'%(n,init(t,d-1,st,True)),'__extension__ (%s)%s'%(n,init(t,d-1,st,True))]
        if not st: i=t[1]; e+=['g_%s'%i,'f_%s()'%i,'*p_%s'%i,'(g_%s)'%i,'(*p_%s)'%i,'p_%s[0]'%i,'(v ? g_%s : f_%s())'%(i,i),'({ g_%s; })'%i,'v ? g_%s : *p_%s'%(i,i),'(&h_%s)->x'%i,'h_%s.x'%i,'((&h_%s)->x)'%i]*1
        return R.choice(e)
    if t[0]=='a' and not br and k<.06 and d>0: return '(%s)%s'%(dec(t,'').strip(),init(t,d-1,st,True))
    if k>.96: return '{ }'
    return '{ '+items(t,d,st)+' }'
def path(t,st):
    out=''; 
    for k in range(R.choice([1,1,1,2,2,3])):
        if t[0]=='a':
            i=R.randrange(t[1]); j=R.randint(i,t[1]-1); out+='[%d ... %d]'%(i,j) if pick(.18) else '[%d]'%i; t=t[2]
        elif t[0]=='r' and fields(t[1]): a,t,w=R.choice(fields(t[1])); out+='.'+a
        else: break
    return out,t
def flat(t,d,st,first=True): # first: the values start an aggregate without braces, whose braces a `{` here would be
    if t[0]=='s': return val(t[1],st) if first or pick(.95) else init(t,d,st)
    if t[0]=='c': return val('double',st) if first else init(t,d,st)
    if not parts(t): return None if first else '{ }'
    if d>0 and t[0]!='a' and pick(.12):
        e=init(t,d,st)
        if e[0]!='{' or not first: return e
    if t[0]=='a' and t[2][0]=='s' and 'char' in t[2][1] and '*' not in t[2][1] and pick(.4): return lit(t[1])
    out=[]
    for k,x in enumerate(parts(t)):
        f=flat(x,d-1,st,first or k==0)
        if f is None: return None
        out.append(f); first=False
    return ', '.join(out)
def items(t,d,st):
    P=parts(t); out=[]; pos=0; n=0
    if len(P)>=2 and P[0]==('s','unsigned char') and pick(.3): return ', '.join(str(R.randint(0,255)) for _ in P)
    lim=R.choice([len(P),len(P),len(P),max(1,len(P)-1),len(P)+1 if pick(.1) else len(P)])
    while n<lim+2 and (pos<lim or pick(.12)):
        n+=1
        if (pick(.13) or pos>=lim) and t[0] in 'ar':
            pa,t2=path(t,st)
            if not pa: break
            out.append(pa+' = '+init(t2,d-1,st)); 
            if t[0]=='a' and pa.count('[')>=1:
                pos=int(pa.split(']')[0].split()[-1].strip('[')) +1
                if pos>=len(P): break
            else: pos=1+next(i for i,x in enumerate(z for z in recs[t[1]][1] if not (z[0] is None and z[2] is not None)) if x[0]==pa[1:].split('.')[0].split('[')[0] or (x[0] is None and pa[1:].split('.')[0].split('[')[0] in [y[0] for y in fields(x[1][1])])) if not recs[t[1]][0] else 1
            if pos>=len(P): lim=0
            if pa.count('[')+pa.count('.')>1: break
            continue
        if pos>=len(P): 
            if pos<lim: out.append(num(st)) # in excess: clang ignores designators behind it
            break
        t2=P[pos]; pos+=1
        f=flat(t2,d-1,st) if t2[0]!='s' and pick(.45) else None
        out.append(f if f is not None else init(t2,d-1,st))
    if not out: return ''
    return ', '.join(out)+(',' if pick(.1) else '')
def show(t,e):
    s=''
    for p,k,u in leaves(t,e):
        if u and k=='_Bool': continue
        f={'int *':'pp','char *':'ps','__int128':'pq'}.get(k) or ('pd' if k in('float','double','long double') else 'pi'); s+='U%s(%s); '%(f,p) if u else '%s(%s); '%(f,p)
    return s
PRE='typedef int V4 __attribute__((vector_size(16))); typedef float F2 __attribute__((vector_size(8))); typedef signed char B8 __attribute__((vector_size(8))); enum E { K1 = 1, K2, K3 = 77 };\nextern int v, w, a[4]; int add(int, int); void pi(long), pd(double), pp(const int*), ps(const char*), pq(__int128), Upi(long), Upd(double), Upp(const int*), Ups(const char*), Upq(__int128);\n'
MAIN=PRE+'#include <stdio.h>\nint v = 2, w = 7, a[4] = { 11, 22, 33, 44 }; int add(int x, int y) { return x + y; }\n'+''.join('void %spi(long x) { printf("%s%%ld ", x); } void %spd(double x) { printf("%s%%a ", x); } void %spp(const int* p) { if (p && !%d) printf("*%%d ", *p); else printf("%s%%d ", p != 0); } void %sps(const char* p) { if (p && !%d) printf("%%s ", p); else printf("%s%%d ", p != 0); } void %spq(__int128 x) { printf("%s%%ld/%%ld ", (long)x, (long)(x >> 64)); }\n'%(U,U,U,U,U,U!='',U,U,U!='',U,U,U) for U in ('','U'))
same={}; n=tests=refused=diff=ud=od=rej=0; k=0
while time.time()-t0<secs:
    recs.clear(); names=0; src=PRE; N=6 if ROWS>200 else 24 if ROWS else 40; done=set()
    pool=[]
    while len(pool)<7:
        t=rec(3) if pick(.75) else typ(3)
        if 0<len(leaves(t,'x'))<60: pool.append(t)
    for i in range(len(recs)):
        if '__done%d'%i in done: continue
        done.add('__done%d'%i); s,b=body(i); src+='typedef %s %s R%d;\n'%(s,b,i)
    G=''
    for i in range(len(recs)): G+='typedef struct { int before; R%d x; } H%d; extern H%d h_%d; extern R%d g_%d, *p_%d; R%d f_%d(void);\n'%((i,)*9)
    src+=G; src+='extern V4 g_V4, *p_V4; V4 f_V4(void); typedef struct { int before; V4 x; } HV4; extern HV4 h_V4; extern F2 g_F2, *p_F2; F2 f_F2(void); typedef struct { int before; F2 x; } HF2; extern HF2 h_F2; extern B8 g_B8, *p_B8; B8 f_B8(void); typedef struct { int before; B8 x; } HB8; extern HB8 h_B8;\n'
    hdr=src.count('\n')
    INF=False; defs=src
    for i in list(range(len(recs)))+['V4','F2','B8']:
        ty='R%s'%i if isinstance(i,int) else i; defs+='static __attribute__((constructor)) void c_%s(void) { unsigned char* b = (unsigned char*)&g_%s; (void)b; }\n'%(i,i)
        defs+='%s g_%s = { %s }, *p_%s = &g_%s; H%s h_%s; %s f_%s(void) { %s r = g_%s; return r; } static __attribute__((constructor)) void d_%s(void) { h_%s.x = g_%s; }\n'%(ty,i,items(('r',i),2,True) if isinstance(i,int) and fields(i) else ('3, 4' if not isinstance(i,int) else ''),i,i,i,i,ty,i,ty,i,i,i,i)
    lines=[]; exact=set(); shows=''
    for f in range(N):
        t=R.choice(pool); st=pick(.4) or ROWS>0; K=R.random() if not ROWS else .9;  INF=st and not .72<=K<.80
        if st and not any(l[1] in('int *','char *') for l in leaves(t,'x')) and (K<.55 or K>=.72): exact.add(f)
        one=init(t,3,st,True)
        if one[0]!='{': one='{ %s }'%one if t[0]=='s' else one
        far=pick(.5)
        if far and not (.72<=K<.80 and st): shows+='void s%d(const %s, unsigned long n) { for (unsigned long i = 0; i < n; i++) { %s} }\n'%(f,dec(t,'(*x)'),show(t,'x[i]'))
        if far and K<.55: lines.append('void s%d(const %s, unsigned long); void t%d(void) { %s%s = %s; s%d(&x, 1); }'%(f,dec(t,'(*x)'),f,'static ' if st else '',dec(t,'x'),one,f))
        elif far and K<.72 and one[0]=='{': lines.append('void s%d(const %s, unsigned long); void t%d(void) { s%d(&(%s)%s, 1); }'%(f,dec(t,'(*x)'),f,f,dec(t,'').strip(),one))
        elif K<.55: lines.append('void t%d(void) { %s%s = %s; %s}'%(f,'static ' if st else '',dec(t,'x'),one,show(t,'x')))
        elif K<.72 and one[0]=='{': lines.append('void t%d(void) { %s* p = &(%s)%s; %s}'%(f,dec(t,'(*z)').replace('(*z)','').strip() if t[0]!='a' else 'typeof(%s)'%dec(t,'').strip(),dec(t,'').strip(),one,show(t,'(*p)')))
        elif K<.80 and st: lines.append('%s%s = %s; void t%d(void) { %s}'%(R.choice(['static ','','_Thread_local ']),dec(t,'x%d'%f),one,f,show(t,'x%d'%f)))
        else:
            its=[]; 
            for _ in range(R.randint(1,4) if not ROWS or not st else R.choice([5,12,30,ROWS])):
                q='[%d] = '%R.randint(0,4 if not ROWS else 40) if pick(.12 if not ROWS else .02) else ''
                if pick(.12 if not ROWS else .04): lo=R.randint(0,3 if not ROWS else 30); q='[%d ... %d] = '%(lo,lo+R.randint(0,3))
                its.append(q+(init(t,3,st) if q or pick(.6 if not ROWS else .97) else (flat(t,3,st) or init(t,3,st))))
            if far: lines.append('void s%d(const %s, unsigned long); void t%d(void) { %s%s = { %s }; pi(sizeof x); s%d(x, sizeof x / sizeof x[0]); }'%(f,dec(t,'(*x)'),f,'static ' if st else '',dec(t,'x[]') if t[0]!='a' else dec(('a',0,t),'x').replace('[0]','[]',1),', '.join(its),f)); continue
            lines.append('void t%d(void) { %s%s = { %s }; pi(sizeof x); for (unsigned long i = 0; i < sizeof x / sizeof x[0]; i++) { %s} }'%(f,'static ' if st else '',dec(t,'x[]') if t[0]!='a' else dec(('a',0,t),'x').replace('[0]','[]',1),', '.join(its),show(t,'x[i]')))
    m=MAIN+src[len(PRE):].split('typedef struct { int before; R0')[0]+shows+''.join('void t%d(void);\n'%i for i in range(N))+'int main(void) {\n'+''.join('t%d(); printf("\\n"); fflush(stdout);\n'%i for i in range(N))+'return 0; }\n'
    open(T+'/m.c','w').write(m); open(T+'/d.c','w').write(defs)
    if subprocess.run(['clang','-w','-c',T+'/m.c','-o',T+'/m.o'],capture_output=True).returncode or subprocess.run(['clang','-w','-c',T+'/d.c','-o',T+'/d.o'],capture_output=True).returncode: rej+=1; continue
    def build(L): open(T+'/a.c','w').write(src+'\n'.join(L)+'\n')
    build(lines); c=subprocess.run(['clang','-w','-ferror-limit=0','-fno-caret-diagnostics','-c',T+'/a.c','-o',T+'/c.o'],capture_output=True,text=True)
    if c.returncode:
        dead={int(x.split(':')[1])-hdr-1 for x in c.stderr.split('\n') if x.startswith('/') and ': error: ' in x}
        if any(i<0 for i in dead): rej+=1; continue
        refused+=len(dead)
        for i in dead: lines[i]='void t%d(void) { }'%i
        build(lines)
        if subprocess.run(['clang','-w','-c',T+'/a.c','-o',T+'/c.o'],capture_output=True).returncode: rej+=1; continue
    n+=1; tests+=N
    def run(o,defs='/d.o'):
        l=subprocess.run(['clang','-no-pie',T+'/m.o',T+defs,o,'-lm','-o',T+'/x'],capture_output=True,text=True)
        if l.returncode: return None,99
        try: r=subprocess.run([T+'/x'],capture_output=True,text=True,errors='replace',timeout=20)
        except subprocess.TimeoutExpired as e: return (e.stdout or b'').decode(errors='replace').split('\n'),98
        return r.stdout.split('\n'),r.returncode
    want,_=run(T+'/c.o')
    # clang returns a structure with an _Atomic member through memory, gcc and we in a register: our objects get definitions from our compiler
    dd=subprocess.run([new+'/buster-cc','-w','-c',T+'/d.c','-o',T+'/dn.o'],capture_output=True,text=True)
    if dd.returncode:
        e=dd.stderr.split('\n')[0]; at=re.search(r':(\d+): error',e); g=subprocess.run(['gcc','-w','-fsyntax-only',T+'/d.c'],capture_output=True,text=True)
        open('/tmp/claude-0/s/848741719886/scratchpad/fz/defs-%d-%d.c'%(seed,n),'w').write(defs)
        print('REFUSED definitions, seed %d file %d: %s\n    gcc: %s\n    %s'%(seed,n,e[-160:],'accepts' if g.returncode==0 else g.stderr.split('error: ')[1].split('\n')[0],defs.split('\n')[int(at.group(1))-1][:900] if at else '')); rej+=1; continue
    if want is None: rej+=1; continue
    keep=lambda: [open('/tmp/claude-0/s/848741719886/scratchpad/fz/i-%d-%d%s.c'%(seed,n,z),'w').write(open(T+'/%s.c'%y).read()) for y,z in (('a',''),('d','-d'),('m','-m'))]
    r=subprocess.run([new+'/'+DN,*FL,'-w','-c',T+'/a.c','-o',T+'/n.o'],capture_output=True,text=True)
    rb=subprocess.run([base+'/'+DN,*FL,'-w','-c',T+'/a.c','-o',T+'/b.o'],capture_output=True,text=True) if base else None
    if r.returncode:
        k+=1; e=r.stderr.strip().split('\n')[0]; print('REFUSED seed %d file %d (base %s): %s'%(seed,n,rb and rb.returncode,e[:200])); 
        try:
            l=lines[int(e.split(':')[1])-hdr-1]; open(T+'/g.c','w').write(src+l+'\n'); g=subprocess.run(['gcc','-w','-fsyntax-only',T+'/g.c'],capture_output=True,text=True)
            print('    gcc: %s\n    %s'%('accepts' if g.returncode==0 else [x for x in g.stderr.split('\n') if 'error' in x][0].split('error: ')[-1][:90],l[:1500]))
        except Exception: pass
        keep(); continue
    got,rc=run(T+'/n.o','/dn.o')
    old=run(T+'/b.o','/dn.o')[0] if base and rb.returncode==0 else None
    if base and rb.returncode==0 and open(T+'/n.o','rb').read()!=open(T+'/b.o','rb').read(): od+=1
    for i in range(N):
        g=got[i] if i<len(got) else 'crash'; q=want[i] if i<len(want) else ''
        if i>=len(got)-1 and rc: g='crash'
        if g==q: continue
        cut=(lambda z: z.split()) if i in exact else (lambda z: [x for x in z.split() if x[0]!='U'])
        g2=cut(g); q2=cut(q)
        if g2==q2: ud+=1; 
        o=cut(old[i]) if old and i<len(old) else None
        if g=='crash' and i>=len(got): continue
        if g2!=q2 and o==g2: same[lines[i][:700]]=(q[:300],g[:300]); continue
        if g2!=q2:
            diff+=g2!=q2; k+=1; 
            if k<8: print('%s seed %d file %d t%d rc %d\n  %s\n  clang %s\n  ours  %s'%(('NEW ' if o==q2 else 'BOTH ' if o else '')+'DIFF' if g2!=q2 else 'union bytes',seed,n,i,rc,lines[i][:700],q[:300],g[:300])); keep()
print('seed %d: %d files, %d tests, clang refused %d, files rejected %d; values that differ %d, only bytes of unions %d; objects that differ from the base %d'%(seed,n,tests,refused,rej,diff,ud,od))
print('as the base, not as clang: %d'%len(same))
for a,b in list(same.items())[:int(os.environ.get('SAME','0'))]: print('  %s\n    clang %s\n    ours  %s'%(a,*b))
subprocess.run(['rm','-r',T])
