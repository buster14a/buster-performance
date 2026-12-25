#!/usr/bin/env python3
# verfuzz.py OLD NEW SECONDS SEED: valid files with one or two changed tokens or a moved declaration, through two buster-wf-opt -O2: verdict, message and object must be equal
import re,sys,random,subprocess,time,os,glob,multiprocessing as mp,collections
S='/tmp/claude-0/s/895168080754/scratchpad'; old,new,secs,seed=sys.argv[1],sys.argv[2],float(sys.argv[3]),int(sys.argv[4]); OPT=sys.argv[5:]; D=S+'/vf3'; os.makedirs(D,exist_ok=True)
B=S+'/D/tests/wavefront/'
files=[(open(f,errors='replace').read(),os.path.dirname(f)) for f in sorted(glob.glob(S+'/wf-inputs/c-testsuite/**/*.c',recursive=True))+sorted(f for d in ('values','opt_exec') for f in glob.glob(B+d+'/*.c') if not f.endswith('_main.c') and os.path.getsize(f)<20000)]
units=[]
for f in ('names/names.txt','references/references.txt'):
    for l in open(B+f):
        if not l.startswith('#') and l.count('|')>=3: units.append((l.rstrip('\n').split('|',3)[3].replace('\\n','\n')+'\n',B))
TOK=re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*|\.?\d(?:[eEpP][+-]|[\w.])*|\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\S')
extra='( ) { } [ ] ; , . -> ? : = == + - * / & ! ~ ++ -- % << >> | ^ && || < >= += -= + - * + - * % << & | 0 1 2.5 "s" int char void struct union enum long double unsigned static extern typedef inline return if else while for sizeof const volatile _Atomic __typeof__'.split()
def chunks(t):
    # file-scope pieces: a line that starts one, up to where the braces close
    out=[];cur=[];d=0
    for l in t.split('\n'):
        cur.append(l)
        if l.lstrip().startswith('#') and d==0 and not l.endswith('\\'): out.append('\n'.join(cur)); cur=[]; continue
        c=re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|//.*','',l); d+=c.count('{')-c.count('}')
        if d<=0 and re.search(r'[;}]\s*$',c): out.append('\n'.join(cur)); cur=[]; d=0
    if cur: out.append('\n'.join(cur))
    return out
def run(d,inc,p,o):
    try:
        r=subprocess.run([d]+OPT+['-w']+inc+['-c',p,'-o',o],capture_output=True,text=True,timeout=20); b=b''
        if r.returncode==0: b=open(o,'rb').read(); os.remove(o)
        return r.returncode,re.sub(r'^.*compile failed \([^)]*\): ','',r.stderr.split('\n')[0])[:140],b
    except subprocess.TimeoutExpired: return -99,'hangs',b''
def work(k):
    rnd=random.Random(seed*1000+k); n=0; ok=0; bad=[]; end=time.time()+secs; p=f'{D}/w{k}.c'
    while time.time()<end:
        t,d=rnd.choice(units if rnd.random()<.4 else files); u=t
        if rnd.random()<.55:
            c=chunks(t)
            if len(c)>2:
                for _ in range(rnd.randrange(1,4)): i=rnd.randrange(len(c)); x=c.pop(i); c.insert(rnd.randrange(len(c)+1),x)
                u='\n'.join(c)
        if u is t or rnd.random()<.3:
            toks=[m.span() for m in TOK.finditer(u)]
            if len(toks)<8: continue
            names=list({u[a:b] for a,b in toks if re.match(r'[A-Za-z_]',u[a:b])}); i=rnd.randrange(len(toks)-1); a,b=toks[i]; w=rnd.choice(names if rnd.random()<.5 else extra); x=rnd.random()
            u=u[:a]+' '+u[b:] if x<.25 else u[:b]+' '+u[a:b]+u[b:] if x<.35 else u[:a]+w+' '+u[b:] if x<.75 else u[:b]+' '+w+' '+u[b:]
        open(p,'w').write(u); n+=1; A=run(old,['-I'+d],p,p+'.o'); Bn=run(new,['-I'+d],p,p+'.o'); ok+=Bn[0]==0
        if A!=Bn:
            cl=subprocess.run(['clang','-std=gnu17','-fsyntax-only','-w','-I'+d,p],capture_output=True).returncode==0
            kind='object' if A[0]==0 and Bn[0]==0 else 'LOST' if Bn[0]==0 else ('REFUSED, clang takes it' if cl else 'new error, as clang') if A[0]==0 else 'message'
            q=f'{D}/{seed}-{k}-{n}.c'; open(q,'w').write(u); bad.append(((kind,)+A[:2],Bn[:2],q,d))
    return n,ok,bad
if __name__=='__main__':
    with mp.Pool(4) as pool: res=pool.map(work,range(4))
    print(sum(r[0] for r in res),'units,',sum(r[1] for r in res),'compile,',sum(len(r[2]) for r in res),'differ')
    g=collections.defaultdict(list)
    for r in res:
        for a,b,q,d in r[2]: g[a,b].append((q,d))
    for (a,b),v in sorted(g.items(),key=lambda x:-len(x[1]))[:40]: print(f'{len(v):4} old {a} | new {b} | {v[0][0]}')
