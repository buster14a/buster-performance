#!/usr/bin/env python3
# mutfuzz.py CC OPT SECONDS SEED [DIR [MAIN]]: with MAIN, main's buster-wf-opt, only where OPT differs from it.
# changes one or two random tokens of valid C files, and compares the verdicts of buster-wf-cc and buster-wf-opt -O2.
# A unit that only one of them refuses, or that crashes one, is written to DIR.
import re,sys,random,subprocess,time,os,glob,multiprocessing as mp
cc,opt,secs,seed=sys.argv[1],sys.argv[2],float(sys.argv[3]),int(sys.argv[4]); base=sys.argv[6] if len(sys.argv)>6 else ''; out=sys.argv[5] if len(sys.argv)>5 else '/tmp/claude-0/s/895168080754/scratchpad/mf'
S='/tmp/claude-0/s/895168080754/scratchpad'; os.makedirs(out,exist_ok=True)
src=sorted(glob.glob(S+'/wf-inputs/c-testsuite/**/*.c',recursive=True))+sorted(f for f in glob.glob(S+'/proto/tests/wavefront/values/*.c') if not f.endswith('_main.c') and os.path.getsize(f)<9000)
TOK=re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*|\.?\d(?:[eEpP][+-]|[\w.])*|\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\S')
extra='( ) { } [ ] ; , . -> ? : = == + - * / % & | && || ! ~ ++ -- += << 0 1 2.5 1.0f "s" int char void struct long double unsigned static extern typedef return if else while for do switch case default break continue goto sizeof const volatile nowhere _Static_assert __typeof__ _Alignof'.split()
def run(d,p,o):
    try:
        r=subprocess.run(d+['-w','-c',p,'-o',o],capture_output=True,text=True,timeout=15); m=r.stderr.split('\n')[0]; return r.returncode,re.sub(r'^.*compile failed \([^)]*\): ','',m)[:140]
    except subprocess.TimeoutExpired: return -99,'hangs'
def work(k):
    rnd=random.Random(seed*1000+k); n=0; bad=[]; end=time.time()+secs; p=f'{out}/w{k}.c'
    while time.time()<end:
        f=rnd.choice(src); t=open(f,errors='replace').read(); lines=t.split('\n')
        # tokens outside directives
        toks=[]; pos=0; cont=False
        for l in lines:
            d=cont or l.lstrip().startswith('#'); cont=d and l.endswith('\\')
            if not d: toks+=[(pos+m.start(),pos+m.end()) for m in TOK.finditer(l)]
            pos+=len(l)+1
        if len(toks)<8: continue
        names=list({t[a:b] for a,b in toks if re.match(r'[A-Za-z_]',t[a:b])}); u=t
        for _ in range(1 if rnd.random()<.8 else 2):
            i=rnd.randrange(len(toks)-1); a,b=toks[i]; c,d=toks[i+1]; w=rnd.choice(names if rnd.random()<.4 else extra); x=rnd.random()
            if x<.25: u=u[:a]+' '+u[b:]
            elif x<.4: u=u[:b]+' '+u[a:b]+u[b:]
            elif x<.5: u=u[:a]+u[c:d]+u[b:c]+u[a:b]+u[d:]
            elif x<.8: u=u[:a]+w+' '+u[b:]
            else: u=u[:b]+' '+w+' '+u[b:]
            break
        inc=['-I'+os.path.dirname(f)]; open(p,'w').write(u); n+=1
        A=run([cc]+inc,p,p+'.a.o'); B=run([opt,'-O2']+inc,p,p+'.b.o')
        if A[0]!=B[0] or (A[0] and A[1]!=B[1]) or A[0] not in(0,1):
            M=run([base,'-O2']+inc,p,p+'.m.o') if base else (-1,'')
            if M==B or (M[0] not in(0,1) and B[0] in(0,1) and B[0]==A[0]): continue
            q=f'{out}/{os.path.basename(f)[:-2]}-{k}-{n}.c'; open(q,'w').write(u); bad.append((os.path.basename(f),q,A,B,M))
    return n,bad
if __name__=='__main__':
    J=4
    with mp.Pool(J) as pool: res=pool.map(work,range(J))
    N=sum(r[0] for r in res); bad=[b for r in res for b in r[1]]
    kinds={}
    for f,q,A,B,M in bad:
        k='crash' if A[0] not in(0,1) or B[0] not in(0,1) else 'opt accepts' if A[0] and not B[0] else 'only opt refuses' if B[0] and not A[0] else 'other message'
        kinds.setdefault((k,(A[1] if k in('opt accepts','crash') else B[1]) ),[]).append((q,A,B,M))
    print(N,'units,',len(bad),'differ')
    with open('/tmp/claude-0/s/895168080754/scratchpad/mf.all','w') as g:
        for (k,m),v in kinds.items():
            for q,A,B,M in v: g.write('\t'.join([k,q,str(A),str(B),str(M)])+'\n')
    for (k,m),v in sorted(kinds.items(),key=lambda x:(x[0][0],-len(x[1]))): print(f'{len(v):4} {k}: {m[:100]} | {v[0][0]} | cc {v[0][1]} | opt {v[0][2]} | main {v[0][3]}'[:470])
