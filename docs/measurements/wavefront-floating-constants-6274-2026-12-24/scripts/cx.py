import random,subprocess,sys,os
# random folded constants: complex arithmetic, float literals, conversions; clang against each driver
random.seed(int(sys.argv[1])); n=int(sys.argv[2]); W='/dev/shm/cx'; os.makedirs(W,exist_ok=True)
suf={'float':'f','double':'','long double':'L'}
ex={'float':(-44,38),'double':(-320,308),'long double':(-4940,4930)}
def lit(t):
    lo,hi=ex[t]; k=random.random()
    if k<.6: s='%d.%de%d'%(random.randrange(10),random.randrange(10**random.randrange(1,12)),random.randrange(-3,4))
    elif k<.7: s='%d.0'%random.randrange(-0,5)
    elif k<.8: s='%d.%de%d'%(random.randrange(10),random.randrange(10**8),random.randrange(lo//2,hi//2))
    elif k<.95: s='0x1.%xp%d'%(random.randrange(16**random.randrange(1,8)),random.randrange(-30,30))
    else: s='%d.%de%d'%(random.randrange(1,10),random.randrange(10**8),random.randrange(lo,hi))
    return s
def real(t): return ('-' if random.random()<.4 else '')+lit(t)+suf[t]
def cx(t): return '(%s %s %si%s)'%(real(t),random.choice('+-'),lit(t),suf[t])
C=[]
for i in range(n):
    t=random.choice(list(suf)); u=random.choice([t,t,t]+list(suf)); op=random.choice('**//+-')
    a=cx(t); b=cx(u); k=random.random()
    if k<.15: a=real(t)
    elif k<.3: b=real(u)
    C.append('%s _Complex c%d = %s %s %s;'%(random.choice([t,t,'double']),i,a,op,b))
open(W+'/c.c','w').write('\n'.join(C)+'\n')
F=[]
for t in suf: F.append('%s f_%s[] = {\n%s\n};'%(t,t.replace(' ','_'),',\n'.join(lit(t)+suf[t] for _ in range(n))))
# longer digit strings, where one rounding differs from two
def longlit(): return '%d.%s'%(random.randrange(3),''.join(str(random.randrange(10)) for _ in range(random.randrange(8,30))))
import struct
def near():
    m=random.randrange(1<<23,1<<24); e=random.randrange(-40,40); from fractions import Fraction as Q
    v=(Q(2*m+1)*Q(2)**(e-24)); d=v
    s=[]; ip=int(d); fr=d-ip; ds=''
    for _ in range(80):
        fr*=10; ds+=str(int(fr)); fr-=int(fr)
        if fr==0: break
    k=random.random()
    if k<.33: ds=ds[:random.randrange(17,40)]
    elif k<.66: ds=ds+'1' if len(ds)<80 else ds
    return '%d.%s'%(ip,ds or '0')
F.append('float near_f[] = {\n%s\n};'%',\n'.join(near()+'f' for _ in range(n)))
F.append('float long_f[] = {\n%s\n};'%',\n'.join(longlit()+'f' for _ in range(n)))
F.append('double long_d[] = {\n%s\n};'%',\n'.join(longlit() for _ in range(n)))
F.append('long double long_l[] = {\n%s\n};'%',\n'.join(longlit()+'L' for _ in range(n)))
F.append('__float128 long_q[] = {\n%s\n};'%',\n'.join(longlit()+'q' for _ in range(n)))
open(W+'/f.c','w').write('\n'.join(F)+'\n')
def data(comp,src,o):
    r=subprocess.run([*comp,'-w','-c',src,'-o',o],capture_output=True,text=True)
    if r.returncode: print(comp[0],src,r.stderr[:300]); return None
    q=subprocess.run(['nm','-S',o],capture_output=True,text=True).stdout.split('\n')
    subprocess.run(['objcopy','-O','binary','-j','.data',o,o+'.bin'],check=True)
    b=open(o+'.bin','rb').read(); d={}
    for l in q:
        p=l.split()
        if len(p)==4: d[p[3]]=(p[2],b[int(p[0],16):int(p[0],16)+int(p[1],16)] if p[2]=='D' else b'\0'*int(p[1],16))
    return d
for src in ('c.c','f.c'):
    ref=data(['clang','-std=gnu17','-fno-common'],W+'/'+src,W+'/ref.o')
    for arm in sys.argv[3:]:
        d=data([arm],W+'/'+src,W+'/x.o')
        if d is None: continue
        if src=='c.c':
            bad=[k for k in ref if d.get(k,(0,b''))[1]!=ref[k][1]]
            print(arm,src,len(ref),'constants,',len(bad),'differ from clang'); 
            for k in bad[:2]: print('   ',C[int(k[1:])],ref[k][1].hex(),d[k][1].hex())
        else:
            for k in ref:
                sz={'f_float':4,'near_f':4,'long_f':4,'f_double':8,'long_d':8}.get(k,16); x=ref[k][1]; y=d[k][1]
                bad=[i for i in range(0,len(x),sz) if x[i:i+sz]!=y[i:i+sz]]
                print(arm,k,len(x)//sz,'literals,',len(bad),'differ',[(x[i:i+sz].hex(),y[i:i+sz].hex()) for i in bad[:1]])
