# Writes the modules' headers and files from today's code, by the table of tools/ci/modules.txt. make.py OUT PROGRAM...
import sys,re,os,collections,fnmatch,subprocess
T='/work/trial/'; ROOT='/work/buster/'
sys.path.insert(0,T); sys.path.insert(0,'/work')
import chunks
from headers import full_table
OUT=sys.argv[1]; PROGRAMS=sys.argv[2:]
files,order,area,moves,owners,outside=full_table(ROOT+'tools/ci/modules.txt')
MAIN={'buster-wf-cc':'tools/wavefront/wf_cc.c','buster-wf-opt':'tools/wavefront/wf_opt_cc.c','buster-wf-cxx':'tools/wavefront/wf_cxx.c','buster-ld':'src/buster/compiler/buster_ld.c','buster-wf':'tools/wavefront/wf_driver.c'}
VERBATIM={'src/buster/compiler/c_wavefront_walk_expr.c','src/buster/compiler/c_wavefront_walk_body.c'} # included twice
SWITCH=set(x for l in open(ROOT+'tools/ci/modules.txt') if l.startswith('switch ') for x in l.split()[1:])
mv=collections.defaultdict(list)
for f,p,m in moves: mv[f].append((p,m))
def home(f,names):
    m=files.get(f)
    for p,x in mv.get(f,()):
        if any(fnmatch.fnmatchcase(n,p) for n in names): m=x
    return m
# --- text without the unit guards, which Mod 4 deletes; the lines keep their numbers
def guard(k,e,l):
    # an expression with other names stays, with the guard's part made 0
    v=re.sub(r'//.*','',e); v=v if k=='if' else ('defined(%s)'%v.strip() if k=='ifdef' else '!defined(%s)'%v.strip())
    v=re.sub(r'defined\s*\(\s*BUSTER_UNIT\w*\s*\)|defined\s+BUSTER_UNIT\w*','0',v); v=re.sub(r'\bBUSTER_UNIT\w*','0',v)
    # whatever else is asked: only a condition that is the same for all answers goes
    v=re.sub(r'defined\s*\(\s*(\w+)\s*\)|defined\s+(\w+)',lambda m:'D_'+(m.group(1) or m.group(2)),v)
    x=re.sub(r'!(?!=)',' not ',v).replace('&&',' and ').replace('||',' or ')
    ns=sorted(set(re.findall(r'\b[A-Za-z_]\w*',x))-{'not','and','or'}); vals=set()
    for b in range(1<<len(ns)): vals.add(bool(eval(x,{'__builtins__':{}},{n:(b>>i)&1 for i,n in enumerate(ns)})))
    if len(vals)!=1: raise SystemExit('unguard: %s'%l)
    val=vals.pop()
    return val
def unguard(text):
    L=text.split('\n'); out=list(L); st=[]
    for i,l in enumerate(L):
        d=re.match(r'\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)',l)
        dead=any(x[0]=='dead' for x in st)
        if d:
            k,e=d.group(1),d.group(2)
            if k in('if','ifdef','ifndef'):
                if 'BUSTER_UNIT' in e:
                    val=guard(k,e,l)
                    st.append(['live' if val else 'dead','guard',val]); out[i]=''; continue
                st.append(['live','other'])
            elif st and st[-1][1]=='guard':
                out[i]=''
                if k=='else': st[-1][0]='dead' if st[-1][2] else 'live'
                elif k=='endif': st.pop()
                else:
                    val=not st[-1][2] and guard('if',e,l); st[-1][0]='live' if val else 'dead'; st[-1][2]=st[-1][2] or val
                continue
            elif k=='endif': 
                if dead: out[i]=''
                st.pop(); continue
        if dead: out[i]=''
    return '\n'.join(out)
TEXT={}
def text(f):
    if f not in TEXT: TEXT[f]=unguard(open(ROOT+f).read())
    return TEXT[f]
CH={}
def pieces(f):
    if f not in CH: CH[f]=chunks.cut(f,text(f))
    return CH[f]
# --- the order of the whole text: files put in where they are included for the first time
def resolve(f,inc):
    for c in('src/'+inc,os.path.normpath(os.path.join(os.path.dirname(f),inc))):
        if os.path.exists(ROOT+c): return c
    return None
seq={}; seen=set(); SYSTEM=[]; count=[0]
INCONDS=collections.defaultdict(set)
def walk(f):
    seen.add(f)
    for c in pieces(f):
        count[0]+=1; seq[id(c)]=count[0]
        if c.kind=='define' and '_GNU_SOURCE' in c.lines[c.lead] and (c.cond,c.lines[c.lead]) not in SYSTEM: SYSTEM.append((c.cond,c.lines[c.lead]))
        if c.kind=='include':
            m=re.search(r'include\s*[<"]([^>"]+)[>"]',c.lines[c.lead])
            g=resolve(f,m.group(1))
            if g is None:
                if (c.cond,c.lines[c.lead]) not in SYSTEM: SYSTEM.append((c.cond,c.lines[c.lead]))
            else:
                INCONDS[g].add((f,c.cond))
                if g not in VERBATIM and g not in seen: walk(g)
for p in PROGRAMS: walk(MAIN[p])
PREFIX={}
def prefix(f,depth=0):
    # the conditions under which a file is read at all: none if any place reads it always
    if f in PREFIX: return PREFIX[f]
    PREFIX[f]=()
    ps=[prefix(g,depth+1)+c for g,c in INCONDS.get(f,()) if g!=f]
    PREFIX[f]=() if not ps or () in ps or len(set(ps))!=1 else ps[0]
    return PREFIX[f]
for f in list(seen):
    x=prefix(f)
    if x:
        for c in pieces(f): c.cond=x+c.cond
print('files behind a condition:',{f.split('/')[-1]:[l[0][0] for l in x] for f,x in PREFIX.items() if x})
used=[f for f in seen if f in files]
# --- names and kinds of the pieces, by clang's listing
defs=collections.defaultdict(list)
for l in open(T+'raw.txt'):
    w=l.split()
    if len(w)==5 and w[0] in PROGRAMS:
        a,b=map(int,w[2].split('-')); defs[w[1]].append((a,b,w[3],w[4]))
at={}
KIND={}
ASSERTED={} # an assertion that goes with a macro before it: that macro's name
for f in seen:
    lines={}
    for c in pieces(f):
        for n in range(c.first,c.last+1): lines[n]=c
        code=c.lines[c.lead:]
        if c.kind in('define','undef'): c.names=[re.search(r'(?:define|undef)\s+(\w+)',code[0]).group(1)]; KIND[id(c)]=c.kind
    at[f]=lines
    for a,b,k,n in defs.get(f,()):
        c=lines.get(a)
        if c is not None and c.kind=='code':
            # a macro in a definition's middle goes with it
            if k!='macro' and n not in c.names: c.names.append(n)
            if k!='macro': KIND.setdefault(id(c),k)
            elif 'Static_assert' in c.lines[c.lead]: ASSERTED[id(c)]=n
    for c in pieces(f):
        if c.kind=='code' and not c.names:
            s=' '.join(chunks.strip(c.lines[c.lead:])); s=re.sub(r'__attribute__\s*\(\(.*?\)\)|BUSTER_\w+\([^()]*\)','',s)
            h=s.split('{')[0]; m=re.search(r'(\w+)\s*\([^()]*\)?',h) if '=' not in h else re.search(r'(\w+)\s*(?:\[[^]]*\]\s*)*=',h)
            if 'Static_assert' in h: c.names=['_Static_assert']; KIND[id(c)]='assert'
            elif m: c.names=[m.group(1)]; KIND[id(c)]='function' if '=' not in h else 'table'
            else:
                m=re.search(r'\b(?:struct|enum|union)\s+(\w+)',h) or re.search(r'(\w+)\s*;',s)
                c.names=[m.group(1) if m else '?']; KIND[id(c)]='type'
        if c.kind=='code' and 'Static_assert' in c.lines[c.lead]: KIND[id(c)]='assert'
def body(c): return KIND.get(id(c)) in('function','inline') and c.lines[-1].rstrip()=='}'
# --- where each piece goes: its module, and the file there
BASE=lambda f: re.sub(r'\.[ch]$','',f.split('/')[-1])
SHORT={}
def new_name(f):
    n=BASE(f)
    for a,b in(('c_wavefront_opt_',''),('c_wavefront_',''),('foreign_',''),('buster_ld_',''),('wf_','')):
        if n.startswith(a): n=n[len(a):]; break
    return n
own=collections.defaultdict(list)
for f,m in files.items(): own[m].append(f)
def place(f,c):
    m=home(f,c.names); 
    if m is None: return None,None
    if files.get(f)==m:
        fs=[x for x in own[m] if x.endswith('.c')]; stem=new_name(f)
        # a header's functions go to the module's own file
        if f.endswith('.h'): return m,m+'.c'
        return m,(m+'.c' if len(fs)==1 or stem==m or f==fs[0] else m+'_'+stem.replace(m+'_','')+'.c')
    return m,m+('.c' if not own[m] or not any(x.endswith('.c') for x in own[m]) else '_'+new_name(f)+'.c')
WHERE={}
prev=None
for f in used:
    if f in VERBATIM: continue
    prev=None; macros={}
    for c in pieces(f):
        if id(c) in ASSERTED: WHERE[id(c)]=WHERE[macros[ASSERTED[id(c)]]]
        elif KIND.get(id(c))=='assert' and prev is not None: WHERE[id(c)]=WHERE[id(prev)]
        else: WHERE[id(c)]=place(f,c)
        if c.kind=='code' : prev=c if KIND.get(id(c))!='assert' else prev
        if c.kind=='define': macros[c.names[0]]=id(c)
# declarations of functions, tables and types follow the definition
define={}; protos=collections.defaultdict(list)
for f in used:
    if f in VERBATIM: continue
    for c in pieces(f):
        k=KIND.get(id(c))
        if k in('function','inline') and c.kind=='code':
            for n in c.names:
                if body(c): define.setdefault(n,[]).append((f,c))
                else: protos[n].append((f,c))
for n,ps in protos.items():
    if n in define:
        w=WHERE[id(define[n][0][1])]
        for f,c in ps: WHERE[id(c)]=w
# `typedef struct X X;` goes with the structure
tags=collections.defaultdict(list); forward=collections.defaultdict(list)
for f in used:
    if f in VERBATIM: continue
    for c in pieces(f):
        if KIND.get(id(c))=='type' and c.kind=='code':
            s=' '.join(chunks.strip(c.lines[c.lead:])).strip(); m=re.match(r'typedef (struct|union|enum) (\w+) (\w+);$',s)
            if m and m.group(2)==m.group(3): forward[m.group(2)].append((f,c))
            else:
                m=re.match(r'(?:typedef )?(?:struct|union|enum)\s+(\w+)[^;{]*\{',s)
                if m: tags[m.group(1)].append((f,c))
for n,ps in forward.items():
    if n in tags:
        w=WHERE[id(tags[n][0][1])]
        for f,c in ps: WHERE[id(c)]=w; edge_with=True
# --- who needs what
edge=collections.defaultdict(set); lineedge=collections.defaultdict(set)
NAMED=collections.defaultdict(set) # a module, and the structures of later ones that it only points to
for l in open(T+'raw.txt'):
    w=l.rstrip('\n').split(' ')
    if len(w)==12 and w[0] in PROGRAMS:
        uf,ul,tf,tl,k,n=w[1],int(w[2]),w[5],int(w[6]),w[9],w[11]
        if k=='macro' and n in SWITCH: continue
        u=at.get(uf,{}).get(ul); t=at.get(tf,{}).get(tl)
        if uf in VERBATIM: u=('verbatim',uf)
        if t is None or tf not in files or tf in VERBATIM or u is None: continue
        if w[10]=='p' and not isinstance(u,tuple) and id(u) in WHERE and id(t) in WHERE and WHERE[id(u)][0] and WHERE[id(t)][0]:
            a_,b_=WHERE[id(u)][0],WHERE[id(t)][0]
            if a_!=b_ and area.get(a_)==area.get(b_) and order.index(b_)>order.index(a_): NAMED[a_].add(n); continue
        edge[u if isinstance(u,tuple) else id(u)].add((id(t),k))
        if not isinstance(u,tuple): lineedge[(id(u),ul)].add((id(t),k))
# the macros that the conditions around a piece ask for
defines=collections.defaultdict(list)
for f in used:
    if f in VERBATIM: continue
    for c in pieces(f):
        if c.kind=='define': defines[c.names[0]].append(c)
CONDEDGE=collections.defaultdict(set)
for f in used:
    if f in VERBATIM: continue
    for c in pieces(f):
        ns=set(x for lev in c.cond for br in lev for l in br for x in re.findall(r'[A-Za-z_]\w*',re.sub(r'//.*','',l)))
        for n in ns:
            if n in SWITCH: continue
            for d in defines.get(n,()):
                if d is not c and n not in c.names: edge[id(c)].add((id(d),'macro')); CONDEDGE[id(c)].add((id(d),'macro'))
byid={id(c):(f,c) for f in used if f not in VERBATIM for c in pieces(f)}
level=collections.defaultdict(int) # 0 private, 1 for the module's other files, 2 for others
# tables that a macro makes with its own `static`, or whose type has no name: they stay in the header as they are
STAY={'wf_vi_prefix','wf_vi_vex','wf_vi_rest','cxx_queries'}
HOLDS=('type','macro','inline','define','undef','assert')
def holds(c): return any(n in STAY for n in c.names) or KIND.get(id(c),c.kind) in HOLDS or c.kind in('define','undef')
work=[]
def need(t,l):
    if level[t]<l: level[t]=l; work.append(t)
lower=('lower',None)
for u,ts in edge.items():
    if isinstance(u,tuple): um=files[u[1]]; uw=None
    elif u in WHERE and WHERE[u][0]: um,uw=WHERE[u]
    else: um=None; uw=None   # an entry file
    for t,k in ts:
        if t not in WHERE or not WHERE[t][0]: continue
        tm,tw=WHERE[t]
        if tm!=um: need(t,2)
        elif tw!=uw: need(t,1)
# a macro that is taken back goes where those stand that use it in between
SEGMENT={}
segments=[]
for f in used:
    if f in VERBATIM: continue
    open_={}
    for c in pieces(f):
        if c.kind=='define': open_[c.names[0]]=c
        elif c.kind=='undef' and c.names[0] in open_: s=[open_.pop(c.names[0]),c]; segments.append(s); SEGMENT[id(s[0])]=s; SEGMENT[id(s[1])]=s
users=collections.defaultdict(set)
for u,ts in edge.items():
    for x,k in ts: users[x].add(u)
# what stands in a header today stays in one, but for functions and tables, which follow their users
for f in used:
    if f.endswith('.h') and f not in VERBATIM:
        for c in pieces(f):
            if (c.kind in('define','undef','pragma') or holds(c)) and id(c) not in SEGMENT: need(id(c),max(level[id(c)],2 if files[f]==WHERE[id(c)][0] else 0))
# a structure that another module uses without its name, as in sizeof(*p): the compiler asks for it, the uses don't have it
for n in ('WfInitNotes',):
    for f,c in tags.get(n,()): need(id(c),2)
TWIN=collections.defaultdict(set)
for n,ps in forward.items():
    for f,c in tags.get(n,()):
        for g,d in ps: TWIN[id(c)].add(id(d)); TWIN[id(d)].add(id(c))
while work:
    t=work.pop(); f,c=byid[t]; l=level[t]
    for x in TWIN.get(t,()): need(x,l)
    if holds(c): ts=edge.get(t,())
    else:
        # a declaration needs what its own lines name
        code=chunks.strip(c.lines[c.lead:]); n=0
        while n<len(code) and '{' not in code[n] and not re.search(r'(?<![=!<>])=(?!=)',code[n]): n+=1
        ts=[x for q in range(c.first,c.first+n+1) for x in lineedge.get((t,q),())]
        if KIND.get(t)=='table': ts=[x for x in ts if KIND.get(x[0])!='table']
        ts=[x for x in ts if x[1] in('type','macro','enumerator')]+list(CONDEDGE.get(t,()))
    for x,k in ts:
        if x in WHERE and WHERE[x][0]==WHERE[t][0]: need(x,l)
for a,b in segments:
    # with a structure or an inline function in a header, or else in the file with what uses it
    l=max([level[u] for u in users[id(a)] if not isinstance(u,tuple) and u in byid and holds(byid[u][1])]+[0]); level[id(a)]=l; level[id(b)]=l
    if l:
        for x in (a,b): work.append(id(x))
        while work:
            t_=work.pop()
            for x,k in edge.get(t_,()):
                if x in WHERE and WHERE[x][0]==WHERE[t_][0] and level[x]<l: level[x]=l; work.append(x)
    ws=[WHERE[u] for u in users[id(a)] if not isinstance(u,tuple) and u in WHERE]
    if ws and WHERE[id(a)][1]!=ws[0][1]: WHERE[id(a)]=ws[0]; WHERE[id(b)]=ws[0]
print('modules:',len(set(WHERE[i][0] for i in WHERE if WHERE[i][0])),'pieces',len(byid),'in headers',sum(1 for i in byid if level[i]==2),'internal',sum(1 for i in byid if level[i]==1))
import pickle
exec(open(T+'emit.py').read())
