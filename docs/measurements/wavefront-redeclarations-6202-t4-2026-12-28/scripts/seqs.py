# seqs.py BINDIR COUNT SEED [LEN]: random sequences of declarations of x (and y), accepted or refused as clang and gcc do
import random,sys,subprocess,os,json,concurrent.futures as cf
sys.path.insert(0,'/root/t4'); import pairs
B,N,SEED=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); L=int(sys.argv[4]) if len(sys.argv)>4 else 3
rnd=random.Random(SEED)
O=[d for d in pairs.DECL if not any(k in d for k in ('gnu_inline','struct x','union x','enum','typedef','(a)','(a, b)','const int x(void)'))]
FN=[d for d in O if 'x(' in d or d in('F x;','FN x;')]; OB=[d for d in O if d not in FN]
AR=[d for d in OB if '[' in d]
MORE=['extern int (*x)(int (*)[]);','extern int (*x)(int (*)[3]);','extern int (*x)();','extern int (*x)(int);','extern int (*x[])(int);','extern int (*x[2])();','int x(int (*)[], int (*)[2]);','int x(int (*)[3], int (*)[]);','int x(int (*)[], int (*)[]);','int x(int (*)(), int);','int x(int (*)(int), int);','int x(int (*)(char *), int);','int x(int (*)(), long);']
def seq():
    g=rnd.choice([FN,FN,OB,AR,MORE,MORE,MORE])
    base=[rnd.choice(g) for _ in range(L)]
    return '\n'.join(base)
def one(i):
    t=T[i]; p='%s/s%d_%d.c'%(pairs.D,SEED,i); open(p,'w').write(pairs.HEAD+t+'\n')
    v=[pairs.run(['clang','-std=gnu17','-w','-fsyntax-only',p])[0]==0,pairs.run(['gcc','-std=gnu17','-w','-fsyntax-only',p])[0]==0]
    c=pairs.run([B+'/buster-cc','-c',p,'-o',p+'.o']); o=pairs.run([B+'/buster-opt','--wf-opt','-O2','-c',p,'-o',p+'.o2'])
    for f in(p,p+'.o',p+'.o2'):
        if os.path.exists(f): os.unlink(f)
    return v,c,o
T=[seq() for _ in range(N)]
ok=[0,0]; bad=0; split=0; acc=0
with cf.ThreadPoolExecutor(5) as ex:
    for t,(v,c,o) in zip(T,ex.map(one,range(N))):
        if v[0]!=v[1]: split+=1; continue
        acc+=v[0]
        for k,r in enumerate((c,o)):
            if (r[0]==0)==v[0] and r[0] in(0,1): ok[k]+=1
            else:
                bad+=1
                if bad<=12: print('--',('cc','opt')[k],'refs',v[0],'we',r[0],r[1][-90:],'\n'+t)
print('sequences',N,'accepted by both',acc,'split',split,'cc right',ok[0],'opt right',ok[1],'bad',bad)
