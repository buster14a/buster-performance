# Random integer constant expressions with a variable in them, evaluated or not: accepted or refused, and the value, as clang does.
import random,subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
S='/tmp/claude-0/s/675215106676/scratchpad/'; D=S+'ng/'; os.makedirs(D,exist_ok=True)
lo,hi,arms=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3].split(',')
A={'main':[S+'bin/main'],'h4':[S+'bin/h4'],'opt':[S+'bin/buster-wf-opt','-O2']}
def ex(R,d):
    m=R.randrange(12) if d else R.randrange(2)
    if m==0: return R.choice(['0','1','2','3','E0','E3'])
    if m==1: return R.choice(['var','0','1','E3','arr0','7'])
    a=ex(R,d-1)
    if m<4: return '(%s) && (%s)'%(a,ex(R,d-1))
    if m<6: return '(%s) || (%s)'%(a,ex(R,d-1))
    if m<8: return '(%s) ? (%s) : (%s)'%(a,ex(R,d-1),ex(R,d-1))
    if m==8: return '(%s) ?: (%s)'%(a,ex(R,d-1))
    if m==9: return '%s(%s)'%(R.choice(['-','!','~','(int)','(unsigned char)']),a)
    if m==10: return '(%s) %s (%s)'%(a,R.choice(['+','-','*','<','==','|']),ex(R,d-1))
    return R.choice(['sizeof(var)','sizeof(%s)'%a,'(%s)'%a])
W=['enum { V = %s }; int v = V;','int v = sizeof(char[((%s) & 7) + 1]);','struct { int b[((%s) & 7) + 1]; } s; int v = sizeof s;','int w[8] = {[(%s) & 7] = 5}; int v;','int f(int i) { switch (i) { case %s: return 1; } return 0; } int v;']
def val(o,name):
    d=open(o,'rb').read(); import struct
    sh,=struct.unpack_from('<Q',d,40); n,=struct.unpack_from('<H',d,60); S_=[struct.unpack_from('<IIQQQQIIQQ',d,sh+64*t) for t in range(n)]
    for t in S_:
        if t[1]==2:
            st=S_[t[6]]
            for q in range(t[4],t[4]+t[5],24):
                nm,info,oth,sx,v,sz=struct.unpack_from('<IBBHQQ',d,q); z=st[4]+nm
                if d[z:d.index(0,z)].decode()==name: return '0' if sx>=n or S_[sx][1]==8 else str(struct.unpack_from('<8i',d[S_[sx][4]+v:]+b'\0'*32,0)[:8 if name=='w' else 1])
def one(i):
    R=random.Random(i); e=ex(R,4); k=i%len(W); c='enum { E0, E3 = 3 }; int var = 3; extern int arr0;\n'+W[k]%e+'\n'; p=D+'n%d'%i; open(p+'.c','w').write(c); r={}
    for x in ['clang']+arms:
        q=subprocess.run(A.get(x,['clang'])+['-w','-c',p+'.c','-o',p+x+'.o'],capture_output=True,text=True)
        r[x]='r' if q.returncode else val(p+x+'.o','w' if k==3 else 'v') if k<4 else 'ok'
    return i,e,W[k],r
bad={a:0 for a in arms}; acc=n=0; kinds={}; sh=0
def data(x): return str(x)
with ThreadPoolExecutor(4) as X:
    for i,e,w,r in X.map(one,range(lo,hi)):
        n+=1; acc+=r['clang']!='r'
        for a in arms:
            z=lambda x:'0' if x=='(0,)' else x; same=z(r['clang'])==z(r[a])
            if not same:
                bad[a]+=1; t=('refused by clang' if r['clang']=='r' else 'refused here' if r[a]=='r' else 'VALUE',i%len(W),a); kinds[t]=kinds.get(t,0)+1
                if a!='main' and sh<6 and i%len(W)!=1: sh+=1; print(i,a,w[:30],'|',e[:150],'| clang',data(r['clang'])[:40],'got',data(r[a])[:40])
print('expressions',n,'clang accepts',acc,'differ',bad)

for k in sorted(kinds,key=str): print(k,kinds[k])
