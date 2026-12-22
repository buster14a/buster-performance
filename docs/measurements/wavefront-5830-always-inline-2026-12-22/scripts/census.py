import re,sys,collections
S='/tmp/claude-0/s/634105549498/scratchpad/'
ast,cg,obj=sys.argv[1:4]
# body shape per always_inline function
cur=None;info={}
def indent(l):
    m=re.match(r'[ |`-]*',l);return len(m.group(0))
name=None
for l in open(ast,errors='replace'):
    d=indent(l)
    s=l[d:]
    if d==2:
        name=None
        if s.startswith('FunctionDecl'):
            m=re.search(r" (?:implicit |used |referenced |invalid |constexpr )*([A-Za-z_]\w*) '",s)
            if m:
                name=m.group(1); rec=dict(stmts=[],nodes=0,params=0,body=False,ai=False,kinds=collections.Counter())
                rec['_']=s
                info.setdefault(name,[]).append(rec)
    elif name:
        r=info[name][-1]
        if d==4 and s.startswith('ParmVarDecl'): r['params']+=1
        elif d==4 and s.startswith('CompoundStmt'): r['body']=True
        elif d==4 and 'AlwaysInlineAttr' in s: r['ai']=True
        elif r['body'] and d>4:
            k=s.split(' ',1)[0]
            r['kinds'][k]+=1; r['nodes']+=1
            if d==6: r['stmts'].append(k)
ai={}
for n,rs in info.items():
    if any(r['ai'] for r in rs):
        b=[r for r in rs if r['body']]
        if b: ai[n]=b[0]
def shape(r):
    st=r['stmts']
    if not st: return 'empty'
    if len(st)==1 and st[0]=='ReturnStmt':
        if r['kinds']['StmtExpr']: return 'one-expr(stmtexpr)'
        return 'one-expr'
    if len(st)==1 and st[0] not in('IfStmt','ForStmt','WhileStmt','DoStmt','SwitchStmt','CompoundStmt','DeclStmt'): return 'one-void-expr'
    c=[k for k in('ForStmt','WhileStmt','DoStmt','SwitchStmt','GotoStmt','LabelStmt') if r['kinds'][k]]
    if c: return 'loop/switch'
    if r['kinds']['ReturnStmt']==0: return 'straight,void' if not r['kinds']['IfStmt'] else 'if,void'
    if r['kinds']['ReturnStmt']==1 and st[-1]=='ReturnStmt': return 'stmts+final-return' if not r['kinds']['IfStmt'] else 'if+final-return'
    return 'early-return'
# callgrind
names={};calls=collections.Counter();selfc=collections.Counter();fn=None
def nm(t):
    m=re.match(r'\((\d+)\)(?: (.*))?',t)
    if m.group(2): names[m.group(1)]=m.group(2)
    return names[m.group(1)]
skip=False;tot=0
for l in open(cg):
    l=l.rstrip('\n')
    if l.startswith('fn='): fn=nm(l[3:])
    elif l.startswith('cfn='): cfn=nm(l[4:])
    elif l.startswith('calls='): calls[cfn]+=int(l[6:].split()[0]); skip=True
    elif re.match(r'^[+\-*\d]',l):
        if skip: skip=False
        else:
            v=int(l.split()[-1]); selfc[fn]+=v; tot+=v
import subprocess
st=collections.Counter()
for l in subprocess.run(['objdump','-d','--no-show-raw-insn',obj],capture_output=True,text=True).stdout.splitlines():
    m=re.search(r'call\s+\S+ <([\w.]+)>$',l)
    if m: st[m.group(1)]+=1
tc=sum(calls[n] for n in ai); 
print('always_inline functions defined',len(ai),'called statically',sum(1 for n in ai if st[n]),'static sites',sum(st[n] for n in ai),'of',sum(st.values()))
print('executed calls',tc,'of',sum(calls.values()),'self Ir',sum(selfc[n] for n in ai),'of',tot, '%.2f%%'%(100*sum(selfc[n] for n in ai)/tot))
g=collections.defaultdict(lambda:[0,0,0,0])
for n in ai:
    x=g[shape(ai[n])]; x[0]+=1 if st[n] else 0; x[1]+=st[n]; x[2]+=calls[n]; x[3]+=selfc[n]
print('%-22s %6s %7s %10s %7s %7s'%('shape','fns','sites','calls','calls%','selfIr%'))
for k,x in sorted(g.items(),key=lambda t:-t[1][2]): print('%-22s %6d %7d %10d %6.1f%% %6.2f%%'%(k,x[0],x[1],x[2],100*x[2]/max(tc,1),100*x[3]/tot))
print()
for n in sorted(ai,key=lambda n:-calls[n])[:45]:
    if calls[n] or st[n]: print('%-32s sites %4d calls %9d selfIr %5.2f%% params %d nodes %3d %s %s'%(n,st[n],calls[n],100*selfc[n]/tot,ai[n]['params'],ai[n]['nodes'],shape(ai[n]),ai[n]['stmts'][:6]))
