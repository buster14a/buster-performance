# choose.py DIR TREE check | choose.py DIR TREE filter LIMIT COST LARGEST OUT | choose.py DIR TREE mean NUMBERS OUT: model.py's calculation, for a choice
# that has to hold on more than one tree. DIR has the tree's dump-head-UNIT.txt, base90.txt (main's parts), edits-head and deal.txt (real splits).
#   main    prints what the edit of import.c makes main do again, for `filter`: dump-base-UNIT.txt are main's, with its own number, and changed.txt has the
#           real parts that change (UNIT PART).
#   check   compares the calculation with every real edit in deal.txt.
#   filter  writes the numbers below LIMIT that make no unit's largest part larger than main's, and for which the edit of import.c costs at most COST and
#           rebuilds no part above LARGEST.
#   mean    writes for each number in the file NUMBERS the mean cost over an edit in each file, weighted by lines, and the cost of the edit of import.c.
import numpy as np,re,sys,os,collections
S,tree,command=sys.argv[1:4]
# What an unoptimized function (a test's, under --tests-optnone) costs of an optimized one of the same size, fitted to the CPU time of 320 real parts.
# presplit --report counts it in full, so the check does.
OPTNONE=1.0 if command=='check' else 0.163
U=['main','main_unit_link','main_unit_executable','main_unit_dynamic']; M=(1<<64)-1
def mix(h,v):
    with np.errstate(over='ignore'):
        h=np.uint64(h)^(v+np.uint64(0x9e3779b97f4a7c15)+(np.uint64(h)<<np.uint64(6))+(np.uint64(h)>>np.uint64(2))); h=h*np.uint64(0xff51afd7ed558ccd); return h^(h>>np.uint64(33))
class Unit: pass
def load(u):
    r=Unit(); r.files={}; r.f={}
    for l in open('%s/dump-head-%s.txt'%(S,u)):
        w=l.split()
        if w and w[0]=='H': r.files[int(w[1])]=(int(w[2]),w[3] if len(w)>3 else '')
        elif w and w[0]=='F': r.f[int(w[1])]=dict(file=int(w[2]),line=int(w[3]),root=int(w[4]),off=int(w[5]),cost=round(int(w[6])*(OPTNONE if w[7]=='1' else 1.0)),inert=w[7]=='1',imp=w[8]=='1',pin=w[9]=='1',part=int(w[10]),name=w[11],callees=[int(x) for x in w[12:]])
    return r
units={u:load(u) for u in U}
def starts(r,N): return {i:((mix(h,N) if True else 0)>>np.uint64(20))%np.uint64(8) for i,(h,_) in r.files.items()}
def parts(r,N):
    st=starts(r,N); return {i:(np.zeros(len(N),np.int8) if e['pin'] else ((st[e['root']].astype(np.int64)+e['off'])%8).astype(np.int8)) for i,e in r.f.items()}
def costs(r,N): # len(N) x 8
    st=starts(r,N); block=collections.defaultdict(lambda:np.zeros(8,np.int64)); c=np.zeros((len(N),8),np.int64)
    for e in r.f.values():
        if e['pin']: c[:,0]+=e['cost']
        else: block[e['root'],][e['off']]+=e['cost']
    for (f,),b in block.items():
        s=st[f].astype(np.int64)
        for p in range(8): c[:,p]+=b[(p-s)%8]
    return c
def affected(r,path,line,shift):
    own=[i for i,e in r.f.items() if r.files[e['file']][1].endswith('src/buster/'+path)]
    before=[i for i in own if r.f[i]['line']<=line]
    edited=max(before,key=lambda i:r.f[i]['line']) if before else None
    if edited is not None and shift[1] and r.f[edited]['line']!=line-1 and not shift[2](r.f[edited]['line'],line): edited=None
    D={i for i in own if shift[0] and r.f[i]['line']>=line-6 and (edited is None or r.f[i]['line']>=r.f[edited]['line'])}
    if edited is not None:
        D.add(edited)
    # A body that other parts read has no line numbers there, except the ones that assert passes on.
    text=open(tree+'/src/buster/'+path).read().split('\n'); said=lambda i: any('assert(' in l for l in text[r.f[i]['line']-1:next((k for k in range(r.f[i]['line'],len(text)) if text[k]=='}'),len(text))])
    s={i for i in D if r.f[i]['imp'] and (i==edited or said(i))}
    if s:
        if True:
            seen,grow=set(s),True
            while grow:
                grow=False
                for i,e in r.f.items():
                    if not e['inert'] and i not in seen and any(c in s for c in e['callees']):
                        D.add(i); seen.add(i); grow=True
                        if e['imp']: s.add(i)
    return D
def edits():
    text=open(tree+'/src/buster/linker/import.c').read(); at=text[:text.index(' && header->sh_size % entry_size == 0;')].count('\n')+1
    yield 'bench-import','linker/import.c',at,(False,False,None),0
    import glob
    for p in sorted(glob.glob(tree+'/src/buster/*.[ch]')+glob.glob(tree+'/src/buster/linker/*.[ch]')):
        lines=open(p).read().split('\n'); at=[i for i in range(1,len(lines)) if lines[i]=='{' and re.search(r'\)$',lines[i-1]) and not lines[i-1].startswith((' ','#'))]
        name=os.path.relpath(p,tree+'/src/buster')
        if at and os.path.exists('%s/edits-head/%s'%(S,name.replace('/','_'))):
            yield name.replace('/','_'),name,sorted(at,key=lambda i:abs(at.index(i)-len(at)//2))[0]+1,(True,True,lambda a,b:b-a<4),len(lines)
E=[(n,w,{u:affected(units[u],p,l,s) for u in U}) for n,p,l,s,w in edits()]
def evaluate(N,which=None):
    N=np.array(N,np.uint64); C={u:costs(units[u],N) for u in U}; P={u:parts(units[u],N) for u in U}; out={}
    for n,w,d in E:
        if which and n not in which: continue
        total=np.zeros(len(N),np.int64); big=np.zeros(len(N),np.int64)
        for u in U:
            mask=np.zeros((len(N),8),bool)
            for i in d[u]: mask[np.arange(len(N)),P[u][i]]=True
            total+=(C[u]*mask).sum(1); big=np.maximum(big,(C[u]*mask).max(1))
        out[n]=(total,big)
    return C,out

def main_parts():
    r={u:[0]*8 for u in U}
    for u in U:
        for l in open('%s/dump-base-%s.txt'%(S,u)):
            w=l.split()
            if w and w[0]=='F': r[u][int(w[10])]+=round(int(w[6])*(OPTNONE if w[7]=='1' else 1.0))
    return r
if command=='main':
    m=main_parts(); c=[m[u][int(p)] for u,p in (l.split() for l in open(S+'/changed.txt')) if int(p)<8]
    print('the edit of import.c:',sum(c),'largest',max(c),'units',{u:max(m[u]) for u in U})
if command=='check':
    real=collections.defaultdict(dict)
    for l in open(S+'/deal.txt'):
        w=l.split()
        if len(w)==8: real[int(w[0])][w[1]]=(int(w[5]),int(w[7]))
    known=[n for n in sorted(real) if len(real[n])>=len(E)]; C,o=evaluate(known); wrong=n_all=0
    for k,n in enumerate(known):
        for e,(t,b) in o.items():
            n_all+=1; r=real[n][e]
            if abs(int(t[k])-r[0])>60 or abs(int(b[k])-r[1])>60:
                wrong+=1; print('differs',n,e,'model',int(t[k]),int(b[k]),'real',r)
    print('checked %d edits at %d numbers: %d differ'%(n_all,len(known),wrong)); sys.exit(wrong!=0 or n_all==0)
if command=='filter':
    limit,cost,largest,out=int(sys.argv[4]),int(sys.argv[5]),int(sys.argv[6]),sys.argv[7]
    main={u:max(c) for u,c in main_parts().items()}; found=[]
    for a in range(0,limit,20000):
        N=list(range(max(a,1),min(limit,a+20000))); C,o=evaluate(N,['bench-import']); ok=np.ones(len(N),bool)
        for u in U: ok&=C[u].max(1)<=main[u]
        t,b=o['bench-import']; found+=['%d %d %d'%(N[i],t[i],b[i]) for i in np.nonzero(ok&(t<=cost)&(b<=largest))[0]]
    open(out,'w').write('\n'.join(found)+'\n'); print(S,len(found),'numbers below',limit,'pass')
if command=='mean':
    N=[int(l.split()[0]) for l in open(sys.argv[4])]; C,o=evaluate(N); weight=sum(w for _,w,_ in E); mean=sum(w*o[n][0] for n,w,_ in E)/weight
    open(sys.argv[5],'w').write(''.join('%d %.0f %d %d %s\n'%(n,mean[i],o['bench-import'][0][i],o['bench-import'][1][i],' '.join(str(int(C[u][i].max())) for u in U)) for i,n in enumerate(N)))
