# batch.py DRIVERDIR: random initializers in headers, by static inline functions and static objects; batch objects against single ones
import glob,re,subprocess,sys,random,os
S='/tmp/claude-0/s/848741719886/scratchpad/'; D=sys.argv[1]; R=random.Random(int(sys.argv[2]) if len(sys.argv)>2 else 5); T='/dev/shm/batch'; subprocess.run(['rm','-rf',T]); os.makedirs(T)
F=sorted(f for f in glob.glob(S+'fz/i-*.c') if not re.search(r'-[dm]\.c$',f)); R.shuffle(F); n=0; units=[]
for k,f in enumerate(F[:60]):
    L=open(f).read().split('\n'); fn=[]; out=[]
    for l in L:
        m=re.match(r'(void s\d+\(.*?; )?void (t\d+)\(void\)',l)
        if m: l=l.replace('void %s(void)'%m.group(2),'static inline void %s(void)'%m.group(2),1); fn.append(m.group(2))
        out.append(l)
    open(T+'/h%d.h'%k,'w').write('#ifndef H%d\n#define H%d\n'%(k,k)+'\n'.join(out)+'\n#endif\n')
    if subprocess.run(['clang','-w','-fsyntax-only','-xc',T+'/h%d.h'%k],capture_output=True).returncode: continue
    for u in range(3):
        c=R.sample(fn,min(len(fn),R.choice([0,3,12]))); p=T+'/u%d_%d.c'%(k,u); open(p,'w').write('#include "h%d.h"\nvoid use%d_%d(void) { %s }\n'%(k,k,u,' '.join('%s();'%x for x in c))); units.append(p)
R.shuffle(units); bad=0; ref=0
for d in (['buster-cc'],['buster-opt'],['buster-opt','--wf-opt','-O2']):
    ok=[]
    for p in units:
        r=subprocess.run([S+D+'/'+d[0],*d[1:],'-w','-c',p,'-o',p[:-2]+'.one'],capture_output=True,text=True)
        if r.returncode: ref+=1; print('alone refused',p,r.stderr[-160:].strip()) if ref<6 else None
        else: ok.append(p)
    for lanes in ('1','4'):
        os.makedirs(T+'/o',exist_ok=True); r=subprocess.run([S+D+'/'+d[0],*d[1:],'--lanes',lanes,'-w','-c',*ok],cwd=T+'/o',capture_output=True,text=True)
        if r.returncode: print('batch refused',d,lanes,r.stderr[-300:]); bad+=1; continue
        df=[p for p in ok if open(p[:-2]+'.one','rb').read()!=open(T+'/o/'+os.path.basename(p)[:-2]+'.o','rb').read()]
        print(' '.join(d),'lanes',lanes,len(ok),'units',len(df),'differ',df[:3]); bad+=len(df); subprocess.run(['rm','-r',T+'/o'])
print('bad',bad)
