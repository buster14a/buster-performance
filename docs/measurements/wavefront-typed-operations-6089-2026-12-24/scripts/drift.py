#!/usr/bin/env python3
# drift.py CC [CC2]: (each unit's function g has a name of its own in clang's file) every unit of errmat.py, judged by clang: how many does buster-wf-cc accept though clang refuses them, by place?
import sys,os,re,subprocess,multiprocessing as mp,collections,importlib.util
S=os.environ['S']; argv=sys.argv[:]; sys.argv=['errmat',argv[1],argv[1]]
sp=importlib.util.spec_from_file_location('em',S+'/tools/errmat.py'); em=importlib.util.module_from_spec(sp); sp.loader.exec_module(em)
D=S+'/dr'; os.makedirs(D,exist_ok=True); drv=argv[1:]; N=em.PRE.count('\n')
def fn(name,body,ret,t):
    m=re.match(r'(.*\(\*)(\).*)',ret); hd=(m.group(1)+t+'(void)'+m.group(2)) if m else ret+' '+t+'(void)'
    return hd+' { '+body+(' return 0;' if ret=='int' and not body.startswith('return') else '')+' }\n'
def chunk(us):
    w=mp.current_process()._identity[0]; p=f'{D}/w{w}.c'
    open(p,'w').write(em.PRE+''.join(re.sub(r'\bg\(',f'g{k}(',fn(*u,f't{k}')) for k,u in enumerate(us)))
    e=subprocess.run(['clang','-std=gnu17','-fsyntax-only','-w','-ferror-limit=0','-Wno-everything',p],capture_output=True,text=True,errors='replace').stderr
    bad={int(m[1])-N-1 for m in re.finditer(r'^[^\n:]*:(\d+):\d+: (?:fatal )?error: ',e,re.M)}; r=[]
    for k,u in enumerate(us):
        open(p,'w').write(em.PRE+fn(*u,'t0')); r.append((u[0],u[1],k not in bad)+tuple(subprocess.run([d,'-w','-c',p,'-o',p+'.o'],capture_output=True).returncode==0 for d in drv))
    return r
def place(n):
    f=n.split()
    if len(f)==3 and f[1] in em.B: return 'a && b, a || b, a , b' if f[1] in('&&','||',',') else 'binary operator'
    if len(f)==3 and f[1] in em.AS: return 'assignment' if f[1]=='=' else 'compound assignment'
    if f[0].startswith('?:'): return '?:'
    if f[0]=='sizeof': return 'sizeof an operator'
    if f[0] in em.U: return 'unary '+f[0]
    if f[0]=='cast': return 'cast'
    if f[0] in('init','brace','lit'): return 'initializer'
    if f[0]=='static': return 'static initializer'
    if f[0] in('ret','return'): return 'return'
    if f[0] in('arg','argi','arg2','argv','argk'): return 'argument'
    return 'other place '+f[0]
if __name__=='__main__':
    us=list(em.units()); cs=[us[i:i+250] for i in range(0,len(us),250)]
    with mp.Pool(4) as pool: res=[u for r in pool.imap(chunk,cs) for u in r]
    g=collections.OrderedDict()
    for u in res: g.setdefault(place(u[0]),[]).append(u)
    print('units',len(res)); T=[0]*(2*len(drv))
    for n,v in sorted(g.items(),key=lambda x:-sum(u[3] and not u[2] for u in x[1])):
        c=[]
        for i in range(len(drv)): a,b=sum(u[3+i] and not u[2] for u in v),sum(u[2] and not u[3+i] for u in v); c+=[a,b]
        T=[x+y for x,y in zip(T,c)]
        if any(c): ex=[u[1] for u in v if u[-1] and not u[2]][:2]; rf=[u[1] for u in v if u[2] and not u[-1]][:1]; print(f'{n:24}{len(v):6} units  wrongly accepted '+' -> '.join(str(x) for x in c[::2])+'   wrongly refused '+' -> '.join(str(x) for x in c[1::2]),'  ',' '.join(ex)[:90],'| ref:',*rf)
    print('sum',T)
    if len(drv)>1:
        n=[u for u in res if u[2] and u[3] and not u[-1]]; print('NEWLY refused though clang takes them:',len(n),[u[0] for u in n[:8]])
        n=[u for u in res if u[2] and not u[3] and u[-1]]; print('now accepted, and clang takes them:',len(n),[u[0] for u in n[:8]])
        n=[u for u in res if not u[2] and not u[3] and u[-1]]; print('NEWLY accepted though clang refuses them:',len(n),[u[0] for u in n[:8]])
