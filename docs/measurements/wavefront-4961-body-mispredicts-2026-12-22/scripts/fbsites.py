# fbsites.py TOTALK PREFIX [top]: function-body functions only (outer function defined in c_wavefront_lower.c, reached under the body lowering): K misses by function, then sites.
import glob,sys,collections,re
total=float(sys.argv[1]); pat=sys.argv[2]; top=int(sys.argv[3]) if len(sys.argv)>3 else 60
skip=re.compile(r'parse_type|parse_fn_params|decl_type|lower_tile|struct|enum|proto|file_scope|global|static_init|typedef|record')
rows={}; lines={}
for f in glob.glob(pat+'*.txt'):
    for l in open(f):
        a,o,b,t,m,lat=l.split(); r=rows.setdefault(int(a,16),[0,0,0,0,0])
        for i,v in enumerate((o,b,t,m,lat)): r[i]+=int(v)
for f in glob.glob(pat+'*.lines'):
    cur=None
    for l in open(f):
        l=l.rstrip('\n')
        if l.startswith('0x'): cur=int(l,16); lines[cur]=[]
        elif cur is not None: lines[cur].append(l)
M=sum(r[3] for r in rows.values()); sc=total/M
fn=collections.Counter(); ns=collections.Counter(); sites=[]
for a,r in rows.items():
    v=lines.get(a,[])
    if r[3]==0 or len(v)<2 or 'c_wavefront_lower.c' not in v[-1]: continue
    fn[v[-2]]+=r[3]; ns[v[-2]]+=1
    loc=re.sub(r' \(discriminator.*','',v[1].split('/')[-1]).replace('c_wavefront_','').replace('.c','')
    sites.append((r[3],a,r,v[-2],v[0],loc))
T=sum(fn.values())*sc
print('lower.c misses %.1f K of %.1f'%(T,total))
print(' '.join('%s %.1f/%d;'%(n,v*sc,ns[n]) for n,v in fn.most_common(45)))
sites.sort(reverse=True); acc=0
for i,(m,a,r,o,inl,loc) in enumerate(sites[:top]):
    acc+=m*sc
    print('%3d %x %6.2f cum %5.1f  %5.1f%% of %6.1f K taken %3.0f%% wait %4.1f %s%s %s'%(i+1,a,m*sc,acc,100*m/max(1,r[1]),r[1]*sc,100*r[2]/max(1,r[1]),r[4]/m,o,'>'+inl if inl!=o else '',loc))
