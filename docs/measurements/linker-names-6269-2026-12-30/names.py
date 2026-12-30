# names.py TREE WORK TOOL OUT: the list of names that takes the linker's files and their tests apart into modules, for `restructure` (TOOL), from WORK/table.txt
# and WORK/raw.txt (table.py, `modules raw`). WORK/system.json, if it is there, has the system's headers that each new file needs (system.py).
#
# A name's level says where it is declared: 2 in the module's header, since another module names it; 1 in its internal header, since only a sibling file, a test
# or a benchmark does; 0 nowhere.
import sys,re,subprocess,collections,fnmatch,os,json
TREE,W,TOOL,OUT=sys.argv[1:5]
# ---- the table
mods={}; order=[]; moves=[]; areaof={}; area=None
for l in open(W+'/table.txt'):
    w=l.split()
    if w and w[0]=='area': area=w[1]
    elif w and w[0]=='module':
        order.append(w[1]); areaof[w[1]]=area
        for f in w[2:]: mods[f]=w[1]
    elif w and w[0]=='moves': moves+=[(w[1],w[2],n) for n in w[3:]]
pos={m:i for i,m in enumerate(order)}
def home(f,n):
    m=mods.get(f)
    for x,g,p in moves:
        if g==f and fnmatch.fnmatchcase(n,p): m=x
    return m
linker=[m for m in order if areaof[m]=='linker']; base=[m for m in order if areaof[m]=='base']
TOOLS=['src/buster/tools/dev/%s.c'%t for t in ('call_graph','profile','parallel')]   # build/compiler's, whose tests use their private functions
TESTS=TOOLS+[f for f in mods if f.startswith('src/tests/linker/') or f=='src/tests/process.c' or (f.startswith('src/tests/tools/dev/') and f.replace('tests','buster') in TOOLS)]; tmods=[mods[f] for f in TESTS]
TOOLM=[mods[f] for f in TOOLS]
files=[f for f in mods if areaof[mods[f]]=='linker']+TESTS
STATIC=['BUSTER_LINKER_ENTRY']; INLINE=['BUSTER_INLINE','BUSTER_ELSEWHERE']
text={f:open(TREE+'/'+f).read().split('\n') for f in files}
has=lambda f,n: any(re.search(r'\b%s\b'%n,l) for l in text[f])
UNITS='BUSTER_UNIT_DRIVER=0 BUSTER_UNIT_LINK=3 BUSTER_UNIT_EXECUTABLE=4 BUSTER_UNIT_DYNAMIC=5'
def premise(f):
    L=[]
    if any(re.match(r'\s*#\s*(if|elif).*\bBUSTER_UNIT\b',l) for l in text[f]): L.append('decide BUSTER_UNIT=- '+UNITS)
    if has(f,'BUSTER_FOREIGN_DRIVER_STANDALONE'): L.append('decide BUSTER_FOREIGN_DRIVER_STANDALONE=1')
    L+=['means %s static'%n for n in STATIC if has(f,n)]+['means %s inline'%n for n in INLINE if has(f,n)]
    return L
open(W+'/premise.names','w').write('staged\n'+''.join('file %s\n%s\nto %s *\n'%(f,'\n'.join(premise(f)),f) for f in files))
# ---- the pieces
class Piece: pass
pieces=collections.defaultdict(list); byname=collections.defaultdict(list); at={}
for f in files:
    r=subprocess.run([TOOL,'--names',W+'/premise.names','cut',TREE+'/'+f],capture_output=True,text=True)
    if r.returncode: print('cut',f,r.stderr[:300])
    for l in r.stdout.splitlines():
        m=re.match(r'(\d+)-(\d+) (.*)$',l); w=m.group(3).split(); p=Piece(); p.file=f; p.a=int(m.group(1)); p.b=int(m.group(2))
        p.inline='inline' in w; w=[x for x in w if x!='inline']; p.gives=w[0]; p.names=w[1:]; pieces[f].append(p)
        for n in p.names: byname[(f,n)].append(p)
        for n in range(p.a,p.b+1): at[(f,n)]=p
def module(p): return home(p.file,p.names[0]) if p.names else mods[p.file]
def holds(p): return p.gives in ('type','name','typedef','text','assertion') or p.inline   # the whole of it stands in a header
def signature(p):
    r=range(p.a,p.b+1)
    if not holds(p) and p.gives!='prototype':
        q=p.a
        while q<=p.b and not text[p.file][q-1].startswith('{') and not re.search(r'(?<![=!<>])=(?!=)',text[p.file][q-1]): q+=1
        r=range(p.a,q) if q>p.b or text[p.file][q-1].startswith('{') else range(p.a,q+1)
    return r
# A forward typedef or a prototype whose definition stands in another file: that file has the name
BODY=collections.defaultdict(list)
for f in files:
    for p in pieces[f]:
        if p.gives in('body','type','initialized','tentative'):
            for n in p.names: BODY[n].append(f)
def canon(f,n):
    away=(f,n) in byname and all(p.gives in('name','prototype') for p in byname[(f,n)]) and BODY.get(n) and f not in BODY[n]
    return BODY[n][0] if away else f
uses_at=collections.defaultdict(set); users=collections.defaultdict(set)
for l in open(W+'/raw.txt'):
    w=l.split()
    if len(w)!=12: continue
    uf,ul,un,of,on=w[1],int(w[2]),w[4],w[5],w[8]; of=canon(of,on)
    if of in mods and not (uf in text and canon(uf,un)!=uf and any(p.gives=='prototype' for p in byname[(uf,un)])):
        uses_at[(uf,ul)].add((of,on,w[10])); users[(of,on)].add((uf,un))
# ---- levels
level=collections.defaultdict(int); work=[]
def need(f,n,l):
    if level[(f,n)]<l: level[(f,n)]=l; work.append((f,n))
for (f,n),us in list(users.items()):
    if f in text and byname.get((f,n)):
        m=home(f,n)
        for uf,un in us:
            x=home(uf,un)
            if x==m: need(f,n,1 if uf!=f else 0)
            elif x is not None: need(f,n,(2 if x=='T_buster.app.main' else 1) if m in TOOLM else 2 if m in tmods or areaof[x]!='tests' or x=='T_buster.app.ld' else 1)
FORWARD=collections.defaultdict(set)  # module: structures of later modules that it points to
while work:
    f,n=work.pop(); l=level[(f,n)]; m=home(f,n)
    for p in byname[(f,n)]:
        for q in signature(p):
            for of,on,mode in uses_at.get((f,q),()):
                if of in text and byname.get((of,on)):
                    om=home(of,on)
                    if om==m: need(of,on,l)
                    elif mode=='p' and pos[om]>pos[m]: FORWARD[m].add(on)
                    elif pos[om]<=pos[m]: need(of,on,2)
for m in linker: level_types=[(f,n) for f in files for p in pieces[f] for n in p.names if home(f,n)=='converted']
for k in level_types: level[k]=2
# ---- where each name is declared
HEAD=lambda m:'src/buster/linker/%s.h'%m if m not in tmods else [f for f in mods if mods[f]==m][0][:-2]+'.h'
INTERNAL=lambda m:HEAD(m)[:-2]+'_internal.h'
KEEP={'src/buster/linker/link_x86.h','src/buster/linker/runtime_paths.h','src/buster/linker/wire.h','src/buster/linker/inflate.h'}  # headers already
BASEHEAD={}
for m in base:
    for f in mods:
        if mods[f]==m and f.endswith('.h'): BASEHEAD[f]=f
decl=re.compile(r'\b(\w+)\b')
def base_header(f,n):
    if f.endswith('.h'): return f
    m=mods[f]; hs=[h for h in mods if mods[h]==m and h.endswith('.h')]
    for h in sorted(hs,key=lambda h:'internal' in h):
        if re.search(r'\b%s\b'%re.escape(n),open(TREE+'/'+h).read()): return h
    return None
ENTRY={'BUSTER_TEST_CC':'src/tests/paths.h','BUSTER_S8':'src/buster/string.h','BUSTER_S8_INIT':'src/buster/string.h'}  # what the entry files define today, and Mod 4b by hand there
def declared(f,n):
    if areaof[mods[f]]=='tests' and n in ENTRY: return ENTRY[n]
    if areaof[mods[f]]=='base': return base_header(f,n)
    if f not in text: return f if f.endswith('.h') else None
    if f in KEEP: return f
    m=home(f,n); l=level[(f,n)]
    if HEAD(m) in KEEP and l==2 and not byname.get((HEAD(m),n)): l=1
    return None if l==0 else HEAD(m) if l==2 else INTERNAL(m)
def goes(f,p,n):   # the file that has what a piece gives
    m=home(f,n); d=declared(f,n)
    c=f if m==mods[f] else 'src/buster/linker/%s.c'%m
    return d if d is not None and holds(p) else c
# ---- what each new file uses
wants=collections.defaultdict(set)
for f in files:
    for p in pieces[f]:
        n=p.names[0] if p.names else None
        if n is not None and canon(f,n)!=f: continue
        if n is None: out_files=[f]
        else:
            d=declared(f,n); out_files=[goes(f,p,n)]
            if d is not None and not holds(p):
                for q in signature(p):
                    for of,on,mode in uses_at.get((f,q),()): wants[d].add((of,on))
        for q in range(p.a,p.b+1):
            for of,on,mode in uses_at.get((f,q),()): wants[out_files[0]].add((of,on))
    for q in range(1,len(text[f])+1):
        if (f,q) not in at:
            for of,on,mode in uses_at.get((f,q),()): wants[f].add((of,on))
later={(m,n) for m in FORWARD for n in FORWARD[m]}
def headers(o):
    m=next((x for x in order if o in (HEAD(x),INTERNAL(x))),None) if o not in mods else mods[o]
    hs=set()
    for of,on in wants[o]:
        h=declared(of,on)
        if h is not None and h!=o and not ((m,on) in later and o.endswith('.h')): hs.add(h)
    if m in linker+tmods:
        if o.endswith('_internal.h') and (HEAD(m) in KEEP or HEAD(m) in exists): hs.add(HEAD(m))
        if o.endswith('.c'): hs|={h for h in (HEAD(m),INTERNAL(m)) if h in exists or h in KEEP}
        if o==HEAD(m): hs-={INTERNAL(m)}; hs|={h for h in KEEP if mods[h]==m and h!=o}
    return hs
exists=set()
for f in files:
    for p in pieces[f]:
        for n in p.names:
            if canon(f,n)==f:
                d=declared(f,n)
                if d is not None and d not in KEEP: exists.add(d)
rank=lambda h:(0 if areaof.get(mods.get(h,''))=='base' else 1 if h.startswith('src/buster/') else 2, pos[mods[h]] if h in mods else next(pos[m] for m in linker+tmods if h in (HEAD(m),INTERNAL(m))), 'internal' in h, h)
# ---- the order of the sections: a header's declarations come in the order that they need each other
after=collections.defaultdict(set)
for f in files:
    for p in pieces[f]:
        if p.names and level[(canon(f,p.names[0]),p.names[0])]:
            for q in signature(p):
                for of,on,mode in uses_at.get((f,q),()):
                    if of in text and of!=f and byname.get((of,on)) and level[(of,on)] and home(of,on)==module(p): after[f].add(of)
done=[]
def visit(f,trail):
    if f not in done:
        if f in trail: print('a circle of sections:',trail[trail.index(f):]+[f])
        else:
            for g in sorted(after[f]): visit(g,trail+[f])
            done.append(f)
for f in files: visit(f,[])
def wrap(k,where,names):
    L=[]; cur=(k+' '+where).strip()
    for n in names:
        if len(cur)+1+len(n)>150: L.append(cur); cur=(k+' '+where).strip()
        cur+=' '+n
    return L+[cur]
REASONS={'src/buster/linker/write.c':['unseen MADV_POPULATE_WRITE the C library has it'],'src/tests/linker/driver.c':['unseen BUSTER_HOST_STATIC_EXECUTABLE it has two values, and each build here has the first'],
         'src/tests/process.c':['outside environ the C library has it']}   # what `account` asks for
tables=[]; SIZES=json.load(open(W+'/sizes.json')) if os.path.exists(W+'/sizes.json') else {}   # how many elements a table has whose declaration has to say it (sizes.py)
out=['# Which file each definition goes to when Mod 4 makes modules of the linker and its tests (#6269, docs/modules.md, "Mod 4: the linker"). restructure.c reads it,',
     '# and says there what each line means. It is written by a script from what clang says of the parent (docs/modules.md), and is made anew right before the move.',
     'staged','','units compiler','']
for f in done:
    if f in KEEP: continue
    m=mods[f]; ns=collections.OrderedDict()
    for p in pieces[f]:
        for n in p.names: ns.setdefault(n,p)
    out.append('file '+f); out+=premise(f)
    gone=[n for n in ns if canon(f,n)!=f]+[n for n in STATIC+['BUSTER_FOREIGN_DRIVER_STANDALONE'] if (f,n) in byname and n not in ns]
    gone+=[n for n in STATIC+['BUSTER_FOREIGN_DRIVER_STANDALONE'] if n in ns]
    for n in gone:
        if canon(f,n)!=f and any(p.gives=='name' for p in byname[(f,n)]) and not any(p.gives=='name' for p in byname[(canon(f,n),n)]): FORWARD[home(canon(f,n),n)].add(n)
    if gone: out+=wrap('gone','',gone)
    moved=collections.OrderedDict(); pub=collections.OrderedDict(); sizes=[]
    for n,p in ns.items():
        if n in gone: continue
        x=home(f,n); d=declared(f,n)
        if x!=m: moved.setdefault('src/buster/linker/%s.c'%x if x!='converted' else HEAD(x),[]).append(n)
        if d is not None and d not in KEEP: pub.setdefault(d,[]).append(n)   # those headers declare it already
        if d is not None and p.gives=='initialized' and re.search(r'\b%s\[\]'%n,text[f][p.a-1]):
            tables.append((f,n))
            if n in SIZES: sizes.append('%s=%d'%(n,SIZES[n]))
    if sizes: out+=wrap('size','',sizes)
    out+=REASONS.get(f,[])
    for x,nn in moved.items(): out+=wrap('to',x,nn)
    out.append('to %s *'%f)
    for d,nn in pub.items(): out+=wrap('in',d,nn)
    out.append('')
SPDX=['// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception','// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.']
FOR={'zstd':'Decompresses zstd frames of debug sections.','link':"A link's tables: names, symbols, sections, atoms and fixups.",'import':"Reads objects, archives, libraries and the C library's linker scripts.",
 'runtime':"Finds the C runtime's files.",'script':"A linker script's parse tree.",'response':'Arguments from @file.','write':'Lays out, patches and writes an executable.','options':'Options about the output.',
 'order':"The order of names that doesn't depend on lanes.",'resolve':'Opens the inputs, resolves names, picks COMDAT groups and prints input paths.','unwind':'Prunes unwind records.',
 'converted':'The types of a converted link, for `debug` and others that come before `convert`.','debug':'Debug sections, with their strings merged.','convert':'Makes a link of the resolved inputs.',
 'literals':'Merges strings and constants.','gc':'Drops sections that nothing reaches.','icf':'Folds identical sections, between marking and compaction.','place':'Where INSERT and an order file put sections.',
 'relink':'Relocatable output (-r).','driver':'A whole link, from its command line on.','daemon':'Keeps links in memory and patches them.'}
SYSTEM=json.load(open(W+'/system.json')) if os.path.exists(W+'/system.json') else {}
def lead(f):
    L=[]
    for l in text[f]:
        if not l.startswith('//'): break
        L.append(l)
    return L
def emit(o,L):
    s=SYSTEM.get(o,['buster/system.h']); hs=sorted(headers(o)|{'src/'+h for h in s if h.startswith('buster/') and h!='buster/system.h'},key=rank)
    own=[h for h in hs if o.endswith('.c') and o in mods and h in (HEAD(mods[o]),INTERNAL(mods[o]))]
    system=[h for h in s if not h.startswith('buster/') or h=='buster/system.h']; rest=[h for h in hs if h not in own]
    L=L+['']+['#include <%s>'%h[4:] for h in own+rest]+['#include <%s>'%h for h in system]
    m=next((x for x in linker+tmods if o==HEAD(x)),None)
    if m and FORWARD.get(m): L+=['','// Structures of later modules, of which this one only has pointers.']+['typedef struct %s %s;'%(n,n) for n in sorted(FORWARD[m])]
    out.append('new '+o); out.extend('|'+(' '+l if l else '') for l in L); out.append('')
for m in linker+tmods:
    own=[f for f in files if mods[f]==m]
    if HEAD(m) in exists: emit(HEAD(m),SPDX+['//','// '+(FOR[m] if m in FOR else 'What build/compiler calls of %s.'%own[0].split('/')[-1] if m in TOOLM else 'What other tests use of %s.'%own[0].split('/')[-1]),'#pragma once'])
    if INTERNAL(m) in exists: emit(INTERNAL(m),SPDX+['//','// What the files of `%s` share, and what its tests look at.'%m.split('.')[-1],'#pragma once'])
    for f in own:
        if f not in KEEP and not f.endswith('.h'): emit(f,lead(f))
json.dump(tables,open(W+'/tables.json','w'))
open(OUT,'w').write('\n'.join(out).rstrip('\n')+'\n')
lv=collections.Counter((level[(p.file,p.names[0])],p.gives if not p.inline else 'inline') for f in files for p in pieces[f] if p.names and p.gives not in('name','prototype') and canon(f,p.names[0])==f)
print('declared for others',dict((g,c) for (l,g),c in lv.items() if l==2)); print('internal',dict((g,c) for (l,g),c in lv.items() if l==1)); print('forward',{m:sorted(v) for m,v in FORWARD.items()}); print(len(exists),'new headers')
