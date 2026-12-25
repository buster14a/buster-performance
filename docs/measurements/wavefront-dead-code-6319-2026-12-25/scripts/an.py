# an.py lua|sqlite: cycle samples by function of main (base) and the change (new). FILES has the sample files that perf script could
# read of the 30 that were made (3 rounds of 10 copies; the hold's time ran out): counts are per file, so a missing one doesn't count as a gain.
import subprocess,bisect,re,sys
c=sys.argv[1]; FILES={'lua':{'base':27,'new':27},'sqlite':{'base':27,'new':26}}[c]; RUNS={'lua':48,'sqlite':40}[c]
def T(b):
    t=[]
    for l in subprocess.run(['nm','-n',b],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==3 and p[1] in 'tTwWi': t.append((int(p[0],16),re.sub(r'\.\d+$','',p[2])))
    return t
t={'base':T('bin/base.0'),'new':T('bin/new.0')}; A={a:[x[0] for x in t[a]] for a in t}; r={a:{} for a in t}
s=100003/RUNS/1000
for a in t:
    for l in open(f'cy.{c}.{a}'):
        k,ip=l.split(); ip=int(ip,16)
        f='KERNEL' if ip>1<<47 else 'other' if ip>0x900000 else t[a][bisect.bisect_right(A[a],ip)-1][1]
        r[a][f]=r[a].get(f,0)+int(k)/FILES[a]
for a in t: print(a,'k cycles a run %.0f'%(sum(r[a].values())*s),'kernel %.0f'%(r[a].get('KERNEL',0)*s))
ks=sorted(set(r['base'])|set(r['new']),key=lambda f:-abs(r['new'].get(f,0)-r['base'].get(f,0)))
for f in ks[:34]:
    b,x=r['base'].get(f,0),r['new'].get(f,0); print(f'  {f:44} {b*s:8.1f}k {(x-b)*s:+7.1f}k  ({(x-b)/max(1,(b/FILES['base']+x/FILES['new']))**.5:+.1f} sd)')
def body(b):
    out={}; cur=None
    for l in subprocess.run(['objdump','-d','--no-show-raw-insn',b],capture_output=True,text=True).stdout.splitlines():
        m=re.match(r'^[0-9a-f]+ <(.*)>:$',l)
        if m: cur=re.sub(r'\.\d+$','',m[1]); out[cur]=[]
        elif cur and '\t' in l: out[cur].append(re.sub(r'\b[0-9a-f]{5,}\b','X',re.sub(r'<[^>]*>','',re.sub(r'#.*','',re.sub(r'0x[0-9a-f]{5,}|-?0x[0-9a-f]+\(%rip\)','X',l.split('\t',1)[1])))))
    return out
bb,bn=body('bin/base.0'),body('bin/new.0'); g={}
for f in set(r['base'])|set(r['new']):
    k='kernel' if f=='KERNEL' else 'new function' if f not in bb else 'gone' if f not in bn else 'same code' if bb[f]==bn[f] else 'changed code'
    v=g.setdefault(k,[0,0]); v[0]+=r['base'].get(f,0); v[1]+=r['new'].get(f,0)
for k,v in g.items(): print(f'{k:14} {v[0]*s:9.0f}k {(v[1]-v[0])*s:+8.1f}k')
ch=[f for f in ks if f in bb and f in bn and bb[f]!=bn[f]]
print('changed code:'); 
for f in ch[:16]: print(f'  {f:44} {r["base"].get(f,0)*s:8.1f}k {(r["new"].get(f,0)-r["base"].get(f,0))*s:+7.1f}k  instructions {len(bb[f])} -> {len(bn[f])}')
print('new:',', '.join(f'{f} {r["new"][f]*s:.1f}k' for f in sorted((f for f in r['new'] if f not in bb and f!='KERNEL'),key=lambda f:-r['new'][f])[:22]))
