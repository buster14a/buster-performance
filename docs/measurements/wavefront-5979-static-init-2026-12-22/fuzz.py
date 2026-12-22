import random,subprocess,sys,os,concurrent.futures as cf
S='/tmp/claude-0/s/675215106676/scratchpad/'; W=S+'fz/'; os.makedirs(W,exist_ok=True)
seed=int(sys.argv[1]); wf=S+'bin/'+sys.argv[2]; N=600; R=random.Random(seed)
def par(s,p=.3): return '('+s+')' if R.random()<p else s
def stre(fl):
    n=R.randint(1,5); pfx=R.choice(['','','','L','u','U','u8'])
    body=''.join(R.choice(['a','b','c','z','0','\\1','\\2','\\3','\\x7f','\\377' if pfx in('','u8') else 'q']) for _ in range(n))
    lit=pfx+'"'+body+'"'
    if pfx=='' and R.random()<.2: lit+=' "'+R.choice(['x','\\4y'])+'"'
    i=R.randint(0,n-1); L=par(par(lit,.5),.2)
    idx=R.choice([str(i),str(i),'(%d + %d)'%(i,0),'%d + 0'%i,'(1 ? %d : 9)'%i,'(%d - 1)'%(i+1),'(char)%d'%i,'E%d'%i])
    k=R.random()
    if k<.4: return L+'['+idx+']'
    if k<.8:
        a=idx if idx[0]=='(' and idx[-1]==')' and '(char' not in idx else '('+idx+')' if not idx.isalnum() else idx
        return par(a,.3)+'['+L+']'
    if i==0 or R.random()<.5: return '*'+L
    return ('*('+L+' + %d)'%i) if fl else L+'['+idx+']'
VARS=['xf','xd','xl','xu','xi','xuc','xs','xb','xul','xa[1]','(xa)[xi]','*xp','xs1.u','xs1.f','xs1.b5','xs1.b32','xq->f','xq->u','xq[1].b5','xld','-xf','~xu','(xu)','(int)xf','(float)xi','xf + 1','xu + 1','xi * xl','xf > 1','!xf','(xu ? xf : 1)','(xi && xf)','xuc + xs','xfa[1]','*xfa']
def cexp(d,fl):
    v=R.choice(VARS); c=ex(d-1,fl); 
    if R.random()<.3: v='('+v+' '+R.choice(['+','*','-','<','&&'])+' '+ex(0,fl)+')'
    k=R.random()
    if k<.4: return '(1 ? '+c+' : '+v+')'
    if k<.7: return '(0 ? '+v+' : '+c+')'
    if k<.8: return '(0 && '+v+')'
    if k<.9: return '(1 || '+v+')'
    return '(1 ? (0 ? '+v+' : '+c+') : '+R.choice(VARS)+')'
def ex(d,fl):
    if fl and d>0 and TY and R.random()<.35: return cexp(d,fl)
    k=R.random()
    if d<=0 or k<.25:
        c=R.random()
        if c<.6: return stre(fl)
        if c<.7 and fl==2: return R.choice(['1.5','0.25f','2.0L','3e2'])
        return R.choice(['1','2','7','\'a\'','3u','5L','E2','sizeof(int)'])
    if k<.40: return R.choice(['-','~','!','+','(char)','(unsigned char)','(long)','(unsigned)','(_Bool)','(short)']) .replace('~','~' if fl!=2 else '-')+ '('+ex(d-1,fl)+')'
    if k<.50: return '('+ex(d-1,fl)+' ? '+ex(d-1,fl)+' : '+ex(d-1,fl)+')'
    ops=['+','-','*','<','>','==','!=','&&','||'] + ([] if fl==2 else ['&','|','^'])
    return par(ex(d-1,fl)+' '+R.choice(ops)+' '+ex(d-1,fl),.8)
TY=len(sys.argv)>4
pre='enum { E0, E1, E2, E3, E4 };\nextern float xf, xfa[2]; extern double xd; extern long xl; extern unsigned xu, xa[3], *xp; extern int xi; extern unsigned char xuc; extern short xs; extern _Bool xb; extern unsigned long xul; extern long double xld; struct Z { unsigned u; float f; unsigned b5 : 5, b32 : 32; }; extern struct Z xs1, *xq;\n'
its=[]
for i in range(N):
    t=R.choice(['D','D','F','I','I','S'] if TY else ['D','D','F','I','I','E','B','X','S','A','C'])
    fl=2 if t=='F' else (1 if t in 'DIS' else 0)
    e=ex(R.randint(0,3),fl)
    d={'D':'double a = %s;','F':'float a = %s;','I':'long a = %s;','S':'long h(void) { static double q = %s; return (long)(q * 4); }',
       'E':'long g(void) { enum { Q = (char)(%s) }; return Q; }','B':'struct { unsigned f : ((%s) & 15) + 1; } a = { ~0u };',
       'X':'int a[(((%s) & 15) + 1)] = {1};','A':'long g(void) { int q[((%s) & 15) + 1]; return sizeof q; }',
       'C':'long g(void) { switch (77) { case ((%s) & 15) + 70: return 1; } return 0; }'}[t]%e
    its.append((t,d))
def one(i):
    t,d=its[i]; p=W+'%d_%d'%(seed,i)
    open(p+'.c','w').write(pre+d+'\n')
    if t in 'SEAC': m='extern long %s(void);int printf(const char*,...);int main(void){printf("%%ld",%s());return 0;}'%(('h','h') if t=='S' else ('g','g'))
    else: m=None
    def run(cc,o):
        x=subprocess.run(cc+['-std=gnu17','-w','-c',p+'.c','-o',o],capture_output=True,text=True)
        if x.returncode: return 'REFUSE '+(x.stderr.strip().split('\n')[0][-110:])
        if m:
            open(p+'m.c','w').write(m); subprocess.run(['clang','-w','-no-pie',p+'m.c',o,'-o',o+'.x']); return subprocess.run([o+'.x'],capture_output=True,text=True).stdout
        return subprocess.run('nm -S %s | awk \'$4=="a"{print $2}\'; objdump -s -j .data -j .bss -j .rodata %s 2>/dev/null | grep "^ "'%(o,o),shell=True,capture_output=True,text=True).stdout
    c=run(['clang'],p+'c.o'); w=run([wf],p+'w.o')
    def norm(z):
        if z.startswith('REFUSE') or m: return z
        L=z.split('\n'); size=int(L[0],16) if L[0] else 0
        by=b''.join(bytes.fromhex(''.join(l[6:41].split())) for l in L[1:] if l); by=by[:size].ljust(size,b'\0'); return by.hex()
    c,w=norm(c),norm(w)
    for q in(p+'.c',p+'c.o',p+'w.o',p+'m.c',p+'c.o.x',p+'w.o.x'):
        if os.path.exists(q): os.remove(q)
    if c.startswith('REFUSE'): return ('clangref',None)
    if w.startswith('REFUSE'): return ('refused',(d,w))
    return ('ok',None) if c==w else ('WRONG',(d,c,w))
cnt={}; bad=[]
with cf.ThreadPoolExecutor(4) as x:
    for k,v in x.map(one,range(N)):
        cnt[k]=cnt.get(k,0)+1
        if v: bad.append((k,)+v)
print(seed,sys.argv[2],cnt)
for b in sorted(bad,key=lambda b:(b[0]!='WRONG',len(b[1])))[:int(sys.argv[3])]: print(b)
