import random,subprocess,sys,os,re
seed,cc,secs=int(sys.argv[1]),sys.argv[2],float(sys.argv[3])
import time
random.seed(seed); d=f'{os.environ["S"]}/fz{seed}'; os.makedirs(d,exist_ok=True); os.chdir(d)
def lit(q,n):
    out=[]
    for _ in range(n):
        out.append(random.choice(['\\\\','\\"',"\\'",'\\n','\\b','\\101','\\x41 ','a','b','0',' ','/*','//','#','"' if q=="'" else "'",'xyzw'*random.randint(1,14)]) if q=='"' else random.choice(['\\\\',"\\'",'\\n','a','"','\\101']))
    return q+(''.join(out) or 'e')+q
def spl(t,nl,p):
    r=[]
    for i,c in enumerate(t):
        if i and random.random()<p*(6 if t[i-1] in '\\1x4' else 1):
            r.append(('\\'+nl)*random.choice([1,1,1,2]))
        r.append(c)
    return ''.join(r)
def data(o):
    b=open(o,'rb').read()
    secs={}
    for l in subprocess.run(['readelf','-SW',o],capture_output=True,text=True).stdout.splitlines():
        m=re.match(r'\s*\[\s*(\d+)\] (\S+)\s+(\S+)\s+\S+ (\S+)',l)
        if m: secs[m[1]]=(m[3],int(m[4],16))
    r={}
    for l in subprocess.run(['readelf','-sW',o],capture_output=True,text=True).stdout.splitlines():
        f=l.split()
        if len(f)==8 and f[4]=='GLOBAL' and f[6] in secs:
            t,off=secs[f[6]]; sz=int(f[2],0); r[f[7]]=b'\0'*sz if t=='NOBITS' else b[off+int(f[1],16):off+int(f[1],16)+sz] if f[3]=='OBJECT' else b''
    return r
end=time.time()+secs; n=bad=rej=old=0
while time.time()<end:
    nl=random.choice(['\n','\n','\r\n']); L=['#define I(x) x','#define T(x) #x','#define D(x) 1']
    for k in range(12):
        p=random.choice([0.02,0.1,0.3]); s=lambda q='"',m=8: spl(lit(q,random.randint(1,m)),nl,p)
        c=random.randrange(12); cs=lambda: '"\\\\'+nl+'n'+s()[1:]
        if c==0: L.append(f'const char s{k}[]={s()} {s()};')
        elif c==1: L+= [f'#define M{k} {s()} {s()}',f'const char s{k}[]=M{k};']
        elif c==2: L.append(f'const char s{k}[]=I({s()} I({s()}));')
        elif c==3: L.append(f'const char s{k}[]=T({cs()} , {lit(chr(39),1)});'.replace(' , ',' '))
        elif c==4: L.append(f'const __WCHAR_TYPE__ s{k}[]='+spl('L',nl,p)+s()+';')
        elif c==5: L.append(f'const int s{k}='+spl("'"+random.choice(['\\\\','\\n',"\\'",'\\b','a','\\101'])+"'",nl,.5)+';')
        elif c==6: L+=['#if 0',f'#define Z {s()}',s(),'#error '+s(),'#endif']
        elif c==7: v=random.choice(['\\\\','\\n',"\\'",'\\b','a']); L+=["#if "+spl("'"+v+"'",nl,.5)+" == '"+v+"'",f'int s{k}=1;','#endif']
        elif c==8: L.append(f'const char s{k}[]=I({s()}) /* {s()} */; int l{k}=__LINE__;'.replace('*/','* /',0) )
        elif c==9: L+= [f'#pragma zz {s()}',f'int p{k}=__LINE__;']
        elif c==10: L+= [f'#define F{k}(x) {s()} x {s()} #x',f'const char s{k}[]=F{k}({cs()});']
        else: L.append(spl(f'const char s{k}[]=',nl,.05)+s('"',30)+f'; int q{k}=__LINE__; const char*r{k}[]={{{s()},{s()}}};')
    src=nl.join(L)+nl
    open('a.c','w',newline='').write(src)
    n+=1
    if subprocess.run(['clang','-w','-c','a.c','-o','c.o'],capture_output=True).returncode: rej+=1; continue
    r=subprocess.run([cc,'-c','a.c','-o','w.o'],capture_output=True,text=True,timeout=20)
    A=data('c.o'); B=data('w.o') if r.returncode==0 else {}
    J=re.sub(r'\\\r?\n','',src); open('j.c','w',newline='').write(J)
    rj=subprocess.run([cc,'-c','j.c','-o','j.o'],capture_output=True,text=True,timeout=20)
    C=data('j.o') if rj.returncode==0 else {}
    pre=A.keys()-{k for k in A if C.get(k)==A[k]}
    if any(A[k]!=C.get(k) and k[0]=='s' for k in A): old+=1
    if any(A[k]!=B.get(k) and (k[0]!='s' or C.get(k)==A[k]) for k in A if rj.returncode==0) or (r.returncode and not rj.returncode):
        bad+=1; open(f'bad{bad}.c','w',newline='').write(src)
        if bad<=3: print(seed,bad,r.stderr[:150],[k for k in A if A[k]!=B.get(k)][:4])
print('seed',seed,'n',n,'clang-refused',rej,'bad',bad,'joined-too',old)
