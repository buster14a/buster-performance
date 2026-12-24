# --- levels of declarations follow the definition
for n,ps in protos.items():
    if n in define:
        l=max(level[id(c)] for f,c in define[n])
        for f,c in ps: level[id(c)]=l
pos={m:i for i,m in enumerate(order)}
# --- which modules each module's pieces use
uses=collections.defaultdict(set); header_uses=collections.defaultdict(set)
sig={}
for u,ts in edge.items():
    if isinstance(u,tuple): um=files[u[1]]
    elif u in WHERE and WHERE[u][0]: um=WHERE[u][0]
    else: continue
    for t,k in ts:
        if t in WHERE and WHERE[t][0] and WHERE[t][0]!=um:
            uses[um].add(WHERE[t][0])
            if not isinstance(u,tuple) and level[u]==2 and holds(byid[u][1]): header_uses[um].add((WHERE[t][0],byid[u][1].names[0],byid[t][1].names[0]))
late={m:set(x for x in header_uses[m] if pos[x[0]]>pos[m]) for m in order}
# hooks: what an earlier module's header needs of a later one stands in a header of its own, with all that it needs there
hooks=collections.defaultdict(set); hookers=collections.defaultdict(set)
for u,ts in edge.items():
    if isinstance(u,tuple) or u not in WHERE or level[u]!=2 or not holds(byid[u][1]): continue
    um=WHERE[u][0]
    for x,k in ts:
        if x in WHERE and WHERE[x][0] and pos.get(WHERE[x][0],-1)>pos.get(um,-1): hooks[WHERE[x][0]].add(x); hookers[um].add(WHERE[x][0])
for m in list(hooks):
    st=list(hooks[m])
    while st:
        x=st.pop()
        more=set(TWIN.get(x,()))
        if holds(byid[x][1]): more|=set(y for y,k in edge.get(x,()) if y in WHERE and WHERE[y][0]==m)
        for y in more:
            if y not in hooks[m]: hooks[m].add(y); st.append(y)
    for x in hooks[m]: level[x]=3
    print('hooks of',m,'for',[h for h in hookers if m in hookers[h]],':',sorted(byid[x][1].names[0] for x in hooks[m]))
for n,ps in protos.items():
    if n in define and any(level[id(c)]==3 for f,c in define[n]):
        for f,c in ps: level[id(c)]=3
# --- text
def unstatic(s):
    return re.sub(r'\bstatic\b[ ]?','',s,count=1)
def signature(c):
    # no_builtin is for definitions only
    code=c.lines[c.lead:]; i=code.index('{'); return [re.sub(r'\bBUSTER_HOST_BASELINE\b','__attribute__((target("arch=x86-64,general-regs-only"), section(".text.buster_host_start")))',x) for x in code[:i]]
def split_table(c):
    # the declaration of a table or variable: up to its = at depth 0
    code=c.lines[c.lead:]; S=chunks.strip(code); depth=0
    for i,l in enumerate(S):
        for j,ch in enumerate(l):
            if ch in '([{': depth+=1
            elif ch in ')]}': depth-=1
            elif ch=='=' and depth==0:
                return code[:i]+[code[i][:code[i].index('=')].rstrip() if '=' in code[i] else code[i]]
            elif ch==';' and depth==0: return code[:i]+[code[i][:code[i].index(';')]]
    raise SystemExit('no end of the table %s'%c.names)
SIZES={}
class Out:
    def __init__(s): s.lines=[]; s.open=()
    def cond(s,c):
        k=0
        while k<len(s.open) and k<len(c) and s.open[k]==c[k]: k+=1
        for x in reversed(s.open[k:]): s.lines.append('#endif')
        for x in c[k:]:
            for b in x: s.lines.extend(b)
        s.open=c
    def put(s,c,lines):
        s.cond(c); s.lines.extend(lines)
    def text(s): s.cond(()); return '\n'.join(s.lines)+'\n'
K=collections.defaultdict(Out); H=collections.defaultdict(Out); I=collections.defaultdict(Out); C=collections.defaultdict(Out)
allp=sorted(((seq[id(c)],f,c) for f in used if f not in VERBATIM for c in pieces(f)),key=lambda x:x[0])
counts=collections.Counter(); COPY=set()
def sizes(names):
    # the number of elements of tables that say none, from clang itself
    p=PROGRAMS[0]; H_='-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni'.split()
    src='#include "%s"\n'%MAIN[p]+''.join('_Static_assert(sizeof(%s)/sizeof(%s[0])==0,"SIZE %s");\n'%(n,n,n) for n in names)
    r=subprocess.run(['clang','-std=gnu2x','-I'+ROOT+'src','-I'+ROOT+'tools/wavefront','-I'+ROOT]+H_+['-w','-fsyntax-only','-ferror-limit=0','-x','c','-'],input=src,capture_output=True,text=True,cwd=ROOT).stderr
    out={}
    for m in re.finditer(r"SIZE (\w+).*?evaluates to '(\d+) == 0'",r,re.S): out[m.group(1)]=m.group(2)
    return out
for q,f,c in allp:
    m,w=WHERE[id(c)]
    if m is None: continue
    l=level[id(c)]; k=KIND.get(id(c),c.kind); head=K[m] if l==3 else H[m] if l==2 else I[m]
    # what engine.h itself calls of a later module is declared there, in front of its inline functions
    if l==3 and m in hookers.get('engine',()) and f.endswith('c_wavefront_base.h') and k=='function' and not body(c): head=H['engine']
    if m=='entry':
        w='entry_'+BASE(f)+'.c'
        if c.kind=='include':
            g=resolve(f,re.search(r'include\s*[<"]([^>"]+)[>"]',c.lines[c.lead]).group(1))
            if g and g in outside: C[w].put(c.cond,['#include "%s"'%g.split('/')[-1]]); COPY.add(g)
            continue
        if c.kind in('define','undef') and c.names[0] in SWITCH: continue
        C[w].put(c.cond,c.lines); continue
    if c.kind in('include','pragma'):
        if c.kind=='pragma' and 'once' not in c.lines[c.lead]: C[w].put(c.cond,c.lines)
        g=re.search(r'include\s*[<"]([^>"]+)[>"]',c.lines[c.lead]) if c.kind=='include' else None
        if g and resolve(f,g.group(1)) in VERBATIM: C[w].put(c.cond,c.lines)
        continue
    if c.kind=='define' and c.names[0]=='_GNU_SOURCE': continue
    if c.kind not in('code','define','undef'): (H[m] if f.endswith('.h') else C[w]).put(c.cond,c.lines); continue
    if holds(c):
        if l and k=='inline' and body(c):
            # clang can't make a static variable of a function internal by the pragma: it goes to the file, declared in the header
            lines=list(c.lines); fn=c.names[0]; q=0
            while q<len(lines):
                mm=re.match(r'\s+static (const \w+ (\w+)((?:\[[^]]*\])+)\s*(__attribute__\(\(.*?\)\))?)\s*=',lines[q])
                if mm:
                    e=q
                    while not lines[e].rstrip().endswith(';'): e+=1
                    nn=fn+'_'+mm.group(2); ty=re.sub(r'\b%s\b'%mm.group(2),nn,mm.group(1),count=1)
                    text_=re.sub(r'\b%s\b'%mm.group(2),nn,'\n'.join(lines[q:e+1]),count=1); text_=re.sub(r'\bstatic ','',text_,count=1)
                    head.put(c.cond,['extern '+ty+';']); C[w].put(c.cond,text_.split('\n')); del lines[q:e+1]
                    lines=[re.sub(r'(?<![.>\w])%s\b'%mm.group(2),nn,x) if r>=c.lead else x for r,x in enumerate(lines)]; counts['tables taken out of inline functions']+=1
                else: q+=1
            head.put(c.cond,lines); counts['held in header']+=1; continue
        (head if l else C[w]).put(c.cond,c.lines); counts['held in '+('header' if l==2 else 'internal header' if l else 'file')]+=1
    elif k in('function',):
        if body(c):
            if l:
                s=signature(c); head.put(c.cond,unstatic('\n'.join(s)).split('\n')[:-1]+[unstatic('\n'.join(s)).split('\n')[-1]+';'])
                code=c.lines[c.lead:]; i=code.index('{'); C[w].put(c.cond,c.lines[:c.lead]+unstatic('\n'.join(code[:i])).split('\n')+code[i:])
                counts['functions for others' if l==2 else 'functions inside a module']+=1
            else: C[w].put(c.cond,c.lines); counts['functions of a file']+=1
        else:
            if l: head.put(c.cond,unstatic('\n'.join(c.lines[c.lead:])).split('\n'))
            else: C[w].put(c.cond,c.lines)
    elif k=='table':
        if l:
            d=split_table(c); s='\n'.join(d); t=unstatic(s)
            if re.search(r'\bextern\b',s): head.put(c.cond,c.lines[c.lead:]); continue
            if re.search(r'\w\s*\[\s*\]',t):
                n=sizes([c.names[0]]).get(c.names[0])
                if n: t=re.sub(r'(\b%s\s*)\[\s*\]'%c.names[0],r'\1[%s]'%n,t)
                else: SIZES[c.names[0]]=(m,w)
            head.put(c.cond,('extern '+t+';').split('\n')); C[w].put(c.cond,c.lines[:c.lead]+unstatic('\n'.join(c.lines[c.lead:])).split('\n')); counts['tables for others' if l==2 else 'tables inside a module']+=1
        else: C[w].put(c.cond,c.lines); counts['tables of a file']+=1
    else: raise SystemExit('what is %s %s in %s:%d'%(k,c.names,f,c.first))
print(dict(counts))
if SIZES: print('tables without a size in their declaration:',sorted(SIZES)[:20])
# --- files
import shutil
shutil.rmtree(OUT,ignore_errors=True); os.makedirs(OUT)
sysout=Out(); sysout.lines=['#pragma once']
for cnd,l in SYSTEM: sysout.put(cnd,[l])
open(OUT+'/system.h','w').write(sysout.text())
# the functions that the text included twice makes for B1
for g in sorted(VERBATIM):
    if g in INCONDS:
        for x in re.findall(r'^static (.*\bwf_sink_walk_\w+\(.*\))$',text(g),flags=re.M): H['b1'].put(((('#if defined(BUSTER_WF_IR_SINK) && BUSTER_WF_IR_SINK',),),),[x+';'])
for m,ns in NAMED.items():
    # structures of later modules that this one only points to
    kinds={n:('union' if re.search(r'\bunion %s\b'%n,' '.join(chunks.strip(tags[n][0][1].lines[tags[n][0][1].lead:]))[:200]) else 'struct') for n in ns if n in tags}
    if set(ns)-set(kinds): print('no structure:',m,sorted(set(ns)-set(kinds)))
    H[m].lines=['// structures of later modules, of which this one only has pointers']+['typedef %s %s %s;'%(kinds[n],n,n) for n in sorted(kinds)]+H[m].lines
    counts['names of later structures']+=len(kinds)
headers=[m for m in order if (H[m].lines or K[m].lines) and m!='entry']
def declared(x):
    # what a declaration of X needs: of a function its lines up to the body
    c=byid[x][1]
    if holds(c): return edge.get(x,())
    code=chunks.strip(c.lines[c.lead:]); n=0
    while n<len(code) and '{' not in code[n]: n+=1
    return [y for q in range(c.first,c.first+n+1) for y in lineedge.get((x,q),())]
for m in order:
    if K[m].lines:
        us=set(WHERE[y][0] for x in hooks[m] for y,k in declared(x) if y in WHERE and WHERE[y][0]!=m)
        early=min(pos[h] for h in hookers if m in hookers[h])
        print('   the hooks of',m,'use',sorted(us,key=lambda x:pos[x]))
        open(OUT+'/m_%s_hooks.h'%m,'w').write('// what earlier modules call or know of %s\n#pragma once\n#include "system.h"\n'%m+''.join('#include "m_%s.h"\n'%x for x in headers if x in us and pos[x]<pos[m] and x not in [h for h in hookers if m in hookers[h]])+'\n'+K[m].text())
for m in headers:
    inc=[x for x in headers if x in uses[m] and pos[x]<pos[m]]
    open(OUT+'/m_%s.h'%m,'w').write('// %s\n#pragma once\n#include "system.h"\n'%m+''.join('#include "m_%s.h"\n'%x for x in inc)+''.join('#include "m_%s_hooks.h"\n'%x for x in order if (x in hookers.get(m,()) and m!='engine') or (x==m and K[m].lines))+'\n'+H[m].text())
for m in order:
    if I[m].lines and m!='entry':
        first='#include "m_%s.h"\n'%m if m in headers else '#include "system.h"\n'
        open(OUT+'/m_%s_internal.h'%m,'w').write('// what the files of %s share\n#pragma once\n'%m+first+''.join('#include "m_%s.h"\n'%x for x in headers if x in uses[m] and x!=m)+'\n'+I[m].text())
for g in COPY: shutil.copy(ROOT+g,OUT+'/'+g.split('/')[-1])
os.makedirs(OUT+'/buster/compiler',exist_ok=True)
for g in VERBATIM: open(OUT+'/'+g[4:],'w').write(re.sub(r'^static (.*\bwf_sink_walk_\w+\()',r'\1',text(g),flags=re.M))
for g in COPY:
    for m in re.finditer(r'#\s*include\s*[<"]([^>"]+)[>"]',open(ROOT+g).read()):
        x=resolve(g,m.group(1))
        if x in files:
            os.makedirs(os.path.dirname(OUT+'/'+m.group(1)) or OUT,exist_ok=True); open(OUT+'/'+m.group(1),'w').write('#include "m_%s.h"\n'%files[x])
made={}
for w,o in C.items():
    if not any(l.strip() for l in o.lines): continue
    m=next(WHERE[i][0] for i in WHERE if WHERE[i][1]==w) if not w.startswith('entry_') else 'entry'
    inc=([m] if m in headers else [])+[x for x in headers if (x in uses[m] or m=='entry') and x!=m]
    t='// %s\n#include "system.h"\n'%w+''.join('#include "m_%s.h"\n'%x for x in inc)+('#include "m_%s_internal.h"\n'%m if os.path.exists(OUT+'/m_%s_internal.h'%m) else '')+'\n'+o.text()
    if w.startswith('entry_'): t=t  # its own text
    open(OUT+'/'+w,'w').write(t); made[w]=m
import json
flags={}
for p in PROGRAMS:
    fl=[]
    for c in pieces(MAIN[p]):
        if c.kind=='define' and c.names[0] in SWITCH:
            v=re.sub(r'//.*','',' '.join(c.lines[c.lead:])).split(None,2); val=v[2].strip() if len(v)>2 else ''
            fl.append('-D%s=%s'%(c.names[0],'' if val=='static' else val))
    flags[p]=fl
json.dump({'files':made,'flags':flags,'order':order,'headers':headers},open(OUT+'/made.json','w'),indent=1)
print(len(headers),'headers,',len(made),'files, flags',flags)
