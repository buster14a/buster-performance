import random,subprocess,sys
S='/tmp/claude-0/s/125748726063/scratchpad/x/';D='/home/user/buster/build/m/'
R=random.Random(int(sys.argv[1]));N=int(sys.argv[2])
SC=['int','char','short','long','double','float','_Bool','int*','unsigned','long double','__int128','_Complex double']
def ty(d,defs):
    r=R.random()
    if d==0 or r<.35: return ('s',R.choice(SC))
    if r<.6: return ('a',ty(d-1,defs),R.randint(1,4))
    u=R.random()<.25; fs=[]
    for i in range(R.randint(1,4)):
        if not u and R.random()<.2: fs.append(('b',R.randint(2,20)))
        else: fs.append(ty(d-1,defs))
    defs.append((u,fs)); return ('r',len(defs)-1,u,fs)
def decl(t,n):
    if t[0]=='s': return t[1]+' '+n
    if t[0]=='b': return 'unsigned %s:%d'%(n,t[1])
    if t[0]=='a': return decl(t[1],n+'[%d]'%t[2])
    return 'struct_%d %s'%(t[1],n)
def scalar(t,auto):
    if t[0]=='b': v=str(R.randint(1,3))
    elif t[1]=='int*': v='&gx'
    elif 'double' in t[1] or t[1]=='float': v=str(R.randint(1,9))+'.5'
    elif t[1]=='_Bool': v='1'
    else: v=str(R.randint(1,99))
    if auto and R.random()<.3 and v!='&gx' and t[0]=='s' and t[1]!='_Bool' : v='n'
    return v
def ini(t,auto,d=0):
    if t[0] in 'sb':
        r=R.random()
        if r<.3: return '{}'
        if r<.36 and t[0]=='s' and 'Complex' not in t[1]: return '{{}}'
        if r<.45: return '{'+scalar(t,auto)+'}'
        return scalar(t,auto)
    if R.random()<.12: return '{}'
    items=[]
    n=t[2] if t[0]=='a' else len(t[3])
    pos=0
    for _ in range(R.randint(1,n+3)):
        if pos>=n or R.random()<.4 or (t[0]=='r' and t[2] and items):
            path='';u=t
            while True:
                if u[0]=='a':
                    i=R.randrange(u[2])
                    path+='[%d]'%i;v=u[1]
                else:
                    i=R.randrange(len(u[3]));path+='.f%d'%i;v=u[3][i]
                if u is t: top=i
                u=v
                if u[0] in 'sb' or R.random()<.6: break
            items.append(path+' = '+ini(u,auto,d+1))
            # after a nested designator the position is inside: always designate next
            pos=top+1 if path.count('.')+path.count('[')==1 else n
        else:
            u=t[1] if t[0]=='a' else t[3][pos]
            items.append(ini(u,auto,d+1));pos+=1
        if t[0]=='r' and t[2]: pos=n
    return '{ '+', '.join(items)+' }'
def prints(t,e):
    if t[0]=='b': return ['P((long)%s);'%e]
    if t[0]=='s':
        if t[1]=='int*': return ['P(%s!=0);'%e]
        if 'Complex' in t[1]: return ['P((long)(2*__real__ %s));P((long)(2*__imag__ %s));'%(e,e)]
        return ['P((long)(2*%s));'%e]
    if t[0]=='a': return [x for i in range(t[2]) for x in prints(t[1],e+'[%d]'%i)]
    if t[2]: return ['PB(&%s,%d);'%(e,1)] if False else []
    return [x for i,f in enumerate(t[3]) for x in prints(f,e+'.f%d'%i)]
units=[]
def unit(k):
    defs=[];t=ty(3,defs)
    while t[0]=='s': defs=[];t=ty(3,defs)
    o=[]
    for i,(u,fs) in enumerate(defs):
        o.append('typedef %s { %s } u%d_%d;'%('union' if u else 'struct',' '.join(decl(f,'f%d'%j)+';' for j,f in enumerate(fs)),k,i))
    a=ini(t,False);b=ini(t,True)
    pr=' '.join(prints(t,'v'))
    o.append('static %s = %s;'%(decl(t,'g%d'%k),a))
    o.append('static void t%d(int n){ { __typeof__(g%d)* q = &g%d;\n#define v (*q)\n%s }\n#undef v\n { static %s = %s; %s } { %s = %s; %s } puts(""); }'%(k,k,k,pr,decl(t,'v'),a,pr,decl(t,'v'),b,pr))
    return '\n'.join(o).replace('struct_','u%d_'%k)
src='int printf(const char*,...); int puts(const char*); int gx;\n#define P(x) printf("%ld ",(long)(x))\n'
us=[unit(k) for k in range(N)]
def build(ks,c,o):
    open(S+'f.c','w').write(src+'\n'.join(us[k] for k in ks)+'\nint main(){'+''.join('printf("%d: ");t%d(7);'%(k,k) for k in ks)+'}\n')
    return subprocess.run(c+['-c',S+'f.c','-o',o],capture_output=True,text=True)
ks=[k for k in range(N) if build([k],['clang','-w','-std=gnu23','-fsyntax-only'],'/dev/null').returncode==0]
def out(c,ks,tag):
    k=build(ks,c,S+tag+'.o')
    if k.returncode: return None,k.stderr
    subprocess.run(['clang','-no-pie',S+tag+'.o','-o',S+tag],check=True)
    return subprocess.run([S+tag],capture_output=True,text=True).stdout.splitlines(),''
C={'cc':[D+'buster-cc'],'opt':[D+'buster-opt','--wf-opt','-O2']}
ref,_=out(['clang','-w','-std=gnu23','-O0'],ks,'fr')
bad=0
for n,c in C.items():
    good=ks
    o,e=out(c,ks,'f'+n)
    if o is None:
        good=[]
        for k in ks:
            r=build([k],c,S+'z.o')
            if r.returncode:
                bad+=1
                if bad<6: print(n,'REFUSES',r.stderr[-200:],us[k])
            else: good.append(k)
        o,e=out(c,good,'f'+n)
    m={l.split(':')[0]:l for l in ref}
    for l in o:
        if m[l.split(':')[0]]!=l:
            bad+=1
            if bad<6: print(n,'DIFF\n',l,'\n',m[l.split(':')[0]],'\n',us[int(l.split(':')[0])])
print('seed',sys.argv[1],'valid',len(ks),'of',N,'bad',bad)
