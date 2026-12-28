# toggle.py REPO BASETAG OUT PART...: src/buster of BASETAG with each part's reverse as `#ifdef NO_PART`; parts are the tags b-PART
import sys,subprocess,re,os,collections
repo,base,out=sys.argv[1:4]; parts=sys.argv[4:]
def sh(*a): return subprocess.run(a,cwd=repo,capture_output=True,text=True,errors='surrogateescape').stdout
H=collections.defaultdict(list)
for p in parts:
    d=sh('git','diff','-U0','--no-color',base,'b-'+p,'--','src/buster'); f=None
    for l in d.split('\n'):
        if l.startswith('+++ b/'): f=l[6:]
        elif l.startswith('--- '): pass
        elif l.startswith('@@'):
            m=re.match(r'@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@',l); a,n=int(m[1]),int(m[2] or 1); a=a if n==0 else a-1
            H[f].append([a,a+n,p,[]])
        elif f and l.startswith('+'): H[f][-1][3].append(l[1:])
bad=0
for f in sorted(H):
    L=sh('git','show',base+':'+f).split('\n')
    # whole logical lines
    for h in H[f]:
        while h[0]>0 and L[h[0]-1].endswith('\\'): h[0]-=1; h[3].insert(0,L[h[0]])
        while h[1]<len(L) and ((h[3] and h[3][-1].endswith('\\')) or (h[1]>h[0] and L[h[1]-1].endswith('\\'))): h[3].append(L[h[1]]); h[1]+=1
    # a place whose conditionals don't close goes on into the next one of its part, or line by line
    def open_ifs(ls):
        d=lo=0
        for l in ls:
            t=l.strip()
            if re.match(r'#\s*if',t): d+=1
            elif re.match(r'#\s*endif',t): d-=1
            elif re.match(r'#\s*el',t): lo=min(lo,d-1)
            lo=min(lo,d)
        return d!=0 or lo<0
    J=[]
    for p in dict.fromkeys(h[2] for h in H[f]):
        q=sorted((h for h in H[f] if h[2]==p),key=lambda h:(h[0],h[1])); i=0
        while i<len(q):
            h=q[i]; i+=1
            while open_ifs(L[h[0]:h[1]]) or open_ifs(h[3]):
                if i<len(q) and q[i][0]<=h[1]: n=q[i]; i+=1; h[3]=h[3]+n[3]; h[1]=max(h[1],n[1]); continue
                h[3].append(L[h[1]]); h[1]+=1
                if h[1]-h[0]>4000: raise SystemExit('unbalanced '+f+' '+p)
            J.append(h)
    H[f]=J
    hs=sorted(H[f],key=lambda h:(h[0],h[1])); m=[]
    for h in hs:
        if m and h[0]<m[-1][1] or (m and h[0]==m[-1][0]==m[-1][1]):
            if m[-1][2]==h[2]: # the same part twice after the extension: join them
                k=m[-1]; alt=k[3]+L[k[1]:h[0]]+h[3] if h[0]>=k[1] else None
                if alt is not None: k[3]=alt; k[1]=max(k[1],h[1]); continue
            print('overlap in %s: %s %d-%d with %s %d-%d'%(f,m[-1][2],m[-1][0]+1,m[-1][1],h[2],h[0]+1,h[1])); bad+=1; continue
        m.append(h)
    o=[]; at=0
    for a,b,p,alt in m:
        o+=L[at:a]
        if b>a and alt: o+=['#ifndef NO_'+p]+L[a:b]+['#else']+alt+['#endif']
        elif b>a: o+=['#ifndef NO_'+p]+L[a:b]+['#endif']
        elif alt: o+=['#ifdef NO_'+p]+alt+['#endif']
        at=b
    o+=L[at:]
    open(os.path.join(out,f),'w',errors='surrogateescape').write('\n'.join(o))
    print(f,len(m),'places')
print('overlaps',bad)
