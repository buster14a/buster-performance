#!/usr/bin/env python3
# defmerge.py REPO OURS THEIRS OUT FILE... : merges C files definition by definition, wherever THEIRS has moved a definition among the files.
# The result is THEIRS' files with what OURS changed in each definition since the merge base; written below OUT.
import subprocess,sys,re,os,collections
repo,ours,theirs,out=sys.argv[1:5]; files=sys.argv[5:]
g=lambda *a:subprocess.run(['git','-C',repo]+list(a),capture_output=True).stdout.decode('utf-8','surrogateescape')
base=g('merge-base',ours,theirs).strip(); show=lambda r,f:g('show',f'{r}:{f}')
NAME=re.compile(r'\b(\w+)\s*\(')
def chunks(t):
    # a chunk: the text from behind the last definition to the end of this one; a definition ends with a line `}` or `};` or, at depth 0, with a `;`
    L=t.split('\n'); R=[]; cur=[]; depth=0; com=False; paren=0
    for i,l in enumerate(L):
        cur.append(l); s=l
        # strip strings, characters and comments
        z=''; k=0
        while k<len(s):
            if com:
                e=s.find('*/',k)
                if e<0: k=len(s)
                else: com=False; k=e+2
            elif s.startswith('//',k): k=len(s)
            elif s.startswith('/*',k): com=True; k+=2
            elif s[k] in '"\'':
                q=s[k]; k+=1
                while k<len(s) and s[k]!=q: k+=2 if s[k]=='\\' else 1
                k+=1; z+='0'
            else: z+=s[k]; k+=1
        pp=l.startswith('#') or (len(cur)>1 and cur[-2].endswith('\\'))
        if pp:
            if depth==0 and not l.endswith('\\'):
                if not any(x and not x.startswith('//') and not x.startswith('#') for x in cur) : R.append(cur); cur=[]
            continue
        depth+=z.count('{')-z.count('}'); paren+=z.count('(')-z.count(')')
        if depth==0 and paren==0 and not com and (z.rstrip().endswith('}') or z.rstrip().endswith(';')): R.append(cur); cur=[]
    if cur: R.append(cur)
    return R
def key(c):
    b=[x for x in c if x and not x.startswith('//')]; t='\n'.join(b)
    if not b: return 'comment '+'\n'.join(c)
    if b[0].startswith('#') and len(b)==1 or all(x.startswith('#') for x in b): return 'pp '+t[:200]
    m=re.match(r'(?:#[^\n]*\n)*(.*)',t,re.S); t=m.group(1)
    d='decl ' if t.rstrip().endswith(';') and '{' not in t else 'def '
    x=re.search(r'\b(struct|union|enum)\s+(\w+)\s*\{',t)
    if x and t.index('{')==x.end()-1: return d+x.group(1)+' '+x.group(2)
    x=re.match(r'typedef\b.*?(\w+);\s*$',t,re.S)
    if x: return 'typedef '+x.group(1)
    h=t.split('{')[0].split('=')[0]; h=re.sub(r'__attribute__\s*\(\(.*?\)\)','',h,flags=re.S); h=re.sub(r'BUSTER_\w+(\([^()]*\))?','',h)
    x=re.search(r'\b(\w+)\s*\(',h)
    if x and '=' not in t.split('{')[0]: return d+x.group(1)
    x=re.search(r'(\w+)\s*(\[[^\]]*\]\s*)*$',h.strip().rstrip(';').strip()); return d+(x.group(1) if x else h[:60])
def load(r):
    F=collections.OrderedDict()
    for f in files:
        t=show(r,f)
        if t: F[f]=[(key(c),c) for c in chunks(t)]
    return F
B,O,T=load(base),load(ours),load(theirs)
def index(F):
    D={}; n=collections.Counter()
    for f in F:
        for i,(k,c) in enumerate(F[f]): kk=(k,n[k]); n[k]+=1; D[kk]=(f,i,c)
    return D
def keyed(F):
    n=collections.Counter(); R=collections.OrderedDict()
    for f in F:
        R[f]=[]
        for k,c in F[f]: R[f].append(((k,n[k]),c)); n[k]+=1
    return R
bi,oi=index(B),index(O); TK=keyed(T); ti={k:(f,i) for f in TK for i,(k,c) in enumerate(TK[f])}; OK=keyed(O); tmp='/dev/shm/dm/t'; os.makedirs(tmp,exist_ok=True); conf=[]; st=collections.Counter(); R={f:[[k,c,[]] for k,c in TK[f]] for f in TK}; pre={f:[] for f in TK}
for f in OK:
    prev=None
    for k,c in OK[f]:
        b=bi.get(k)
        if b is not None and b[2]==c: prev=k; continue   # unchanged by us
        if b is None and k not in ti: # new in ours
            a=prev
            if a is not None and a in ti: tf,i=ti[a]; R[tf][i][2].append(c)
            elif f in pre: pre[f].append(c)
            else: conf.append(('new without a place',k))
            st['new']+=1; continue
        if k not in ti: conf.append(('changed here, gone there',k)); st['gone there']+=1; continue
        tf,i=ti[k]; tc=R[tf][i][1]
        if tc==c: st['same change']+=1; prev=k; continue
        bc=b[2] if b else []
        for n,x in (('o',c),('b',bc),('t',tc)): open(f'{tmp}/{n}','w',encoding='utf-8',errors='surrogateescape').write('\n'.join(x)+'\n')
        p=subprocess.run(['git','merge-file','-p','-L','ours','-L','base','-L','main','--diff3',tmp+'/o',tmp+'/b',tmp+'/t'],capture_output=True); m=p.stdout.decode('utf-8','surrogateescape')[:-1].split('\n')
        R[tf][i][1]=m; st['merged' if p.returncode==0 else 'conflict']+=1; prev=k
        if p.returncode: conf.append(('conflict (%d)'%p.returncode,k,tf))
for k,(f,i,c) in bi.items():
    if k not in oi:
        if k in ti:
            tf,j=ti[k]
            if R[tf][j][1]==c or R[tf][j][1]==bi[k][2]: R[tf][j][1]=None; st['deleted']+=1
            else: conf.append(('deleted here, changed there',k,tf)); 
for f in R:
    L=[]
    for c in pre[f]: L+=c
    for k,c,add in R[f]:
        if c is not None: L+=c
        for a in add: L+=a
    p=os.path.join(out,f); os.makedirs(os.path.dirname(p),exist_ok=True); open(p,'w',encoding='utf-8',errors='surrogateescape').write('\n'.join(L))
print(dict(st)); 
for x in conf: print(x)
