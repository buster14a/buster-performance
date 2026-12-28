# model.py DIR TREE [LIMIT]: calculates for --deal 0 to LIMIT what a split would give, from the splitter's own data (dump-head-UNIT.txt: each function's file, place in the
# file's run of parts, cost, callees). Checks itself against the real splits in deal.txt and scan.txt, then lists the numbers that pass:
# in no unit a larger largest part than main's, and for the edit of import.c no more cost and no larger part than main's.
import numpy as np,re,sys,os,collections
S,tree=sys.argv[1:3]; limit=int(sys.argv[3]) if len(sys.argv)>3 else 0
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
        elif w and w[0]=='F': r.f[int(w[1])]=dict(file=int(w[2]),line=int(w[3]),root=int(w[4]),off=int(w[5]),cost=int(w[6]),inert=w[7]=='1',imp=w[8]=='1',pin=w[9]=='1',part=int(w[10]),name=w[11],callees=[int(x) for x in w[12:]])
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
# Check.
real=collections.defaultdict(dict)
for l in open(S+'/deal.txt'):
    w=l.split()
    if len(w)==8: real[int(w[0])][w[1]]=(int(w[5]),int(w[7]))
known=[n for n in sorted(real) if len(real[n])>=len(E)]; C,o=evaluate(known); wrong=n_all=0
for k,n in enumerate(known):
    for e,(t,b) in o.items():
        n_all+=1; r=real[n][e]
        if abs(int(t[k])-r[0])>60 or abs(int(b[k])-r[1])>60:
            wrong+=1
            if wrong<12: print('differs',n,e,'model',int(t[k]),int(b[k]),'real',r)
print('checked %d edits at %d numbers: %d differ'%(n_all,len(known),wrong))
scan=[l.split() for l in open(S+'/scan.txt')]; bad=0
Cs,_=evaluate(range(720),[])
for w in scan[4:]: bad+=list(Cs[w[1]][int(w[0])])!=[int(x) for x in w[2:]]
print('checked %d splits of the scan: %d differ'%(len(scan),bad))
if limit:
    main={u:max(int(x) for x in l.split()[2:]) for l in open(S+'/base90.txt') for u in [l.split()[1]]}; found=[]
    for a in range(0,limit,20000):
        N=list(range(max(a,1),min(limit,a+20000))); C,o=evaluate(N,['bench-import'])
        ok=np.ones(len(N),bool)
        for u in U: ok&=C[u].max(1)<=main[u]
        t,b=o['bench-import']; found+=[N[i] for i in np.nonzero(ok&(t<=282751)&(b<=82711))[0]]
        if a==0: print('of the first %d numbers %d pass the filter of the largest part, %d that of import.c, %d both'%(len(N),ok.sum(),((t<=282751)&(b<=82711)).sum(),len(found)))
    C,o=evaluate(found); weight=sum(w for _,w,_ in E); mean=sum(w*o[n][0] for n,w,_ in E)/weight; big=sum(w*o[n][1] for n,w,_ in E)/weight
    print(len(found),'numbers below',limit,'pass')
    for i in np.argsort(mean)[:25]: print(found[i],'mean cost %.0f largest %.0f'%(mean[i],big[i]),'import',int(o['bench-import'][0][i]),int(o['bench-import'][1][i]),'units',[int(C[u][i].max()) for u in U])
# The same with the functions at a quarter and at three quarters of each file.
if limit:
    import glob
    best=[found[i] for i in np.argsort(mean)[:12]]+[90]
    for share in (0.1,0.25,0.5,0.75,0.9):
        t=np.zeros(len(best)); w_all=0
        for p in sorted(glob.glob(tree+'/src/buster/*.[ch]')+glob.glob(tree+'/src/buster/linker/*.[ch]')):
            lines=open(p).read().split('\n'); at=[i for i in range(1,len(lines)) if lines[i]=='{' and re.search(r'\)$',lines[i-1]) and not lines[i-1].startswith((' ','#'))]
            name=os.path.relpath(p,tree+'/src/buster')
            if not at or not os.path.exists('%s/edits-head/%s'%(S,name.replace('/','_'))): continue
            E[:]=[('x',0,{u:affected(units[u],name,at[min(len(at)-1,int(len(at)*share))]+1,(True,True,lambda a,b:b-a<4)) for u in U})]
            _,o2=evaluate(best); t+=len(lines)*o2['x'][0]; w_all+=len(lines)
        print('function at %.2f:'%share,' '.join('%d:%.0f'%(n,x) for n,x in zip(best,t/w_all)))
