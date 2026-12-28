# names.py TREE OUT: a list of names for `restructure` that takes the linker's files apart into modules, from `modules raw` (raw.txt) and the
# tool's own pieces. Level 2 is what another module names, 1 what only a sibling file, a test or a benchmark names, 0 the rest.
import sys,re,subprocess,collections,fnmatch,os
sys.path.insert(0,'/trial/mod4')
from analyse import mods,order,areaof,home,S
TREE,OUT=sys.argv[1:3]; TOOL='/home/user/wt-mod3c/build/restructure'
pos={m:i for i,m in enumerate(order)}
linker=[m for m in order if areaof[m]=="linker"]
TESTS=[f for f in mods if f.startswith('src/tests/linker/') or f=='src/tests/process.c']
tmods=[mods[f] for f in TESTS]
files=[f for f in mods if areaof[mods[f]]=='linker']+TESTS
class Piece: pass
pieces=collections.defaultdict(list); byname=collections.defaultdict(list)
for f in files:
    for l in subprocess.run([TOOL,'cut',TREE+'/'+f],capture_output=True,text=True).stdout.splitlines():
        m=re.match(r'(\d+)-(\d+) (.*)$',l); w=m.group(3).split(); p=Piece(); p.file=f; p.a=int(m.group(1)); p.b=int(m.group(2))
        p.inline='inline' in w; w=[x for x in w if x!='inline']; p.gives=w[0]; p.names=w[1:]; pieces[f].append(p)
        for n in p.names: byname[(f,n)].append(p)
at={}
for f in files:
    for p in pieces[f]:
        for n in range(p.a,p.b+1): at[(f,n)]=p
text={f:open(TREE+'/'+f).read().split('\n') for f in files}
def module(p): return home(p.file,p.names[0]) if p.names else mods[p.file]
def holds(p): return p.gives in ('type','name','typedef','text','assertion') or p.inline   # the whole of it stands in a header
def signature(p):
    if holds(p) or p.gives=='prototype': return range(p.a,p.b+1)
    q=p.a
    while q<=p.b and not text[p.file][q-1].startswith('{') and not re.search(r'(?<![=!<>])=(?!=)',text[p.file][q-1]): q+=1
    return range(p.a,q+1) if q<=p.b and not text[p.file][q-1].startswith('{') else range(p.a,q)
# A forward typedef or a prototype whose definition stands in another file: that file has the name
BODY={}
for f in files:
    for p in pieces[f]:
        if p.gives in('body','type','initialized','tentative') and p.names:
            for n in p.names: BODY.setdefault(n,[]).append(f)
def canon(f,n):
    if (f,n) in byname and all(p.gives in('name','prototype') for p in byname[(f,n)]) and BODY.get(n) and f not in BODY[n]: return BODY[n][0]
    return f
# all uses, by line
uses_at=collections.defaultdict(set); users=collections.defaultdict(set)
for l in open(S+'raw.txt'):
    w=l.split()
    if len(w)!=12: continue
    uf,ul,un,of,ok,on=w[1],int(w[2]),w[4],w[5],w[7],w[8]
    of=canon(of,on)
    if of in text or of in mods:
        if uf in text and canon(uf,un)!=uf and any(p.gives=='prototype' for p in byname[(uf,un)]): continue   # the prototype goes
        uses_at[(uf,ul)].add((of,on,ok,w[10])); users[(of,on)].add((uf,un))
level=collections.defaultdict(int); work=[]
def need(f,n,l):
    if level[(f,n)]<l: level[(f,n)]=l; work.append((f,n))
for (f,n),us in list(users.items()):
    if f not in text or not byname.get((f,n)): continue
    m=home(f,n)
    for uf,un in us:
        x=home(uf,un)
        if x is None: continue
        if x==m:
            if uf!=f: need(f,n,1)
        elif m in tmods: need(f,n,2)
        elif areaof[x]=='tests' and x not in ('T_buster.app.ld',): need(f,n,1)
        else: need(f,n,2)
FORWARD=collections.defaultdict(set)  # module: names of later modules' structures that it points to
while work:
    f,n=work.pop(); l=level[(f,n)]; m=home(f,n)
    for p in byname[(f,n)]:
        for q in signature(p):
            for of,on,ok,mode in uses_at.get((f,q),()):
                if of not in text or not byname.get((of,on)): continue
                om=home(of,on)
                if om==m: need(of,on,l)
                elif mode=='p' and pos[om]>pos[m]: FORWARD[m].add(on)
                elif pos[om]<=pos[m]: need(of,on,2)
json={}
priv=collections.Counter(level.get((p.file,p.names[0]),0) for f in files for p in pieces[f] if p.names and p.gives not in('name','prototype'))
print('levels',dict(priv)); print('forward',{m:sorted(v) for m,v in FORWARD.items()})
import pickle; pickle.dump((dict(level),{m:sorted(v) for m,v in FORWARD.items()}),open(S+'levels.pickle','wb'))
# ---- the list
FOR={'inflate':'Decompresses zlib streams of debug sections.','zstd':'Decompresses zstd frames of debug sections.','link':"A link's tables: names, symbols, sections, atoms and fixups.",'import':"Reads objects, archives, libraries and the C library's linker scripts.",'runtime':"Finds the C runtime's files.",'script':"A linker script's parse tree.",'response':'Arguments from @FILE.','write':'Lays out, patches and writes an executable.','options':'Options about the output.','order':"The order of names that doesn't depend on lanes.",'resolve':'Opens the inputs, resolves names, picks COMDAT groups.','unwind':'Prunes unwind records.','converted':'The types of a converted link.','debug':'Debug sections, with their strings merged.','convert':'Makes a link of the resolved inputs.','literals':'Merges strings and constants.','gc':'Drops sections that nothing reaches.','icf':'Folds identical sections.','place':'Where INSERT and an order file put sections.','relink':'-r.','driver':'A whole link, from its command line on.','wire':'What the daemon and its clients send each other.','daemon':'Keeps links in memory and patches them.'}
HEAD=lambda m:'src/buster/linker/%s.h'%m if m not in tmods else [f for f in mods if mods[f]==m][0][:-2]+'.h'
for f in TESTS: FOR[mods[f]]='What the other tests use of '+f.split('/')[-1]+'.'
KEEP={'src/buster/linker/link_x86.h','src/buster/linker/runtime_paths.h','src/buster/linker/wire.h','src/buster/linker/inflate.h'}  # headers already
def newfile(p):
    m=home(p.file,p.names[0]); f=p.file
    if m==mods[f]: return f
    return 'src/buster/linker/%s.c'%m
modlevel=collections.defaultdict(set)
for f in files:
    for p in pieces[f]:
        for n in p.names: modlevel[module(p)].add(level[(f,n)])
# which modules a module's files use at all
usesmod=collections.defaultdict(set)
for (uf,ul),ts in uses_at.items():
    if uf not in text: continue
    p=at.get((uf,ul)); um=module(p) if p is not None and p.names else mods[uf]
    for of,on,ok,mode in ts:
        om=home(of,on)
        if om and om!=um and (areaof[om] in('base','linker') or om in tmods): usesmod[um].add(om)
out=['# staged','staged','']
out=['staged','']
def wrap(k,where,names):
    L=[]; cur='%s %s'%(k,where)
    for n in names:
        if len(cur)+1+len(n)>150: L.append(cur); cur='%s %s'%(k,where)
        cur+=' '+n
    L.append(cur); return L
SYS='#include <buster/linker/linker_system.h>'
newtext={}
def lead(f):
    L=[]
    for l in text[f]:
        if l.startswith('//'): L.append(l)
        else: break
    return L
BASEH=['string','isa','os','arena','lane','exit_helper']
def forwards(m):
    return ['']+['// Structures of later modules, of which this one only has pointers.']+['typedef struct %s %s;'%(n,n) for n in FORWARD[m]] if FORWARD.get(m) else []
def includes(m,extra=()):
    L=['#include <buster/%s.h>'%b for b in BASEH]+['#include <buster/linker/%s.h>'%x for x in linker if x in usesmod[m] and x!=m and pos[x]<pos[m]]
    if m in tmods: L+=['#include <buster/linker/%s_internal.h>'%x for x in linker if x in usesmod[m] and 1 in modlevel[x]]+['#include <tests/paths.h>']+['#include <%s>'%HEAD(x)[4:] for x in extra]
    return L
after=collections.defaultdict(set)
for f in files:
    for p in pieces[f]:
        if not p.names or level[(canon(f,p.names[0]),p.names[0])]==0: continue
        for q in signature(p):
            for of,on,ok,mode in uses_at.get((f,q),()):
                if of in text and of!=f and byname.get((of,on)) and level[(of,on)] and home(of,on)==module(p): after[f].add(of)
done=[]; 
def visit(f,trail):
    if f in done: return
    if f in trail: print('a circle of sections:',trail[trail.index(f):]+[f]); return
    for g in sorted(after[f]): visit(g,trail+[f])
    done.append(f)
for f in files: visit(f,[])
for f in done:
    if f in KEEP: continue
    m=mods[f]; ns=collections.OrderedDict()
    for p in pieces[f]:
        for n in p.names: ns.setdefault(n,p)
    out.append('file %s'%f)
    lost=[n for n in ns if canon(f,n)!=f]; follow={}
    for n in lost:
        if any(p.gives=='name' for p in byname[(f,n)]) and not any(p.gives=='name' for p in byname[(canon(f,n),n)]): FORWARD[home(canon(f,n),n)].add(n)
    moved=collections.defaultdict(list)
    for n,p in ns.items():
        x=home(f,n)
        if n in follow: x=home(follow[n],n)
        if x!=m: moved[x].append(n)
    if lost: out+=wrap('gone','',lost)
    for x in list(moved):
        moved[x]=[n for n in moved[x] if n not in lost]
        if not moved[x]: del moved[x]
    for x,nn in moved.items():
        out+=wrap('to','src/buster/linker/%s'%('%s.c'%x if x!='converted' else 'converted.h'),nn)
    out.append('to %s *'%f)
    pub=collections.defaultdict(list); inte=collections.defaultdict(list)
    for n in ns:
        if n in lost: continue
        x=home(follow.get(n,f),n); l=2 if x=='converted' else level[(follow.get(n,f),n)]
        if l==2: pub[x].append(n)
        elif l==1: inte[x].append(n)
    for x in list(pub):
        if HEAD(x) in KEEP: rest=[n for n in pub[x] if not byname.get((HEAD(x),n))]; inte[x]+=rest; del pub[x]
    for x,nn in pub.items(): out+=wrap('in',HEAD(x),nn)
    for x,nn in inte.items(): out+=wrap('in',HEAD(x).replace('.h','_internal.h'),nn)
    out.append('')
SPDX=['// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception','// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.']
def emit(f,lines):
    out.append('new '+f); out.extend('|'+(' '+l if l else '') for l in lines); out.append('')
# what a test's header needs of other tests' headers
hneeds=collections.defaultdict(set)
for f in TESTS:
    for p in pieces[f]:
        if not p.names or level[(f,p.names[0])]==0: continue
        for q in signature(p):
            for of,on,ok,mode in uses_at.get((f,q),()):
                if of in TESTS and of!=f: hneeds[mods[f]].add(mods[of])
print('test headers',{m:sorted(v) for m,v in hneeds.items()})
for m in tmods:
    f=[x for x in TESTS if mods[x]==m][0]
    if 2 in modlevel[m]: emit(HEAD(m),SPDX+['//','// '+FOR[m],'#pragma once','',SYS]+includes(m,sorted(hneeds[m]))+forwards(m))
    emit(f,lead(f)+['',SYS]+includes(m,sorted(x for x in usesmod[m] if x in tmods and 2 in modlevel[x]))+(['#include <%s>'%HEAD(m)[4:]] if 2 in modlevel[m] else []))
for m in linker:
    own=[f for f in files if mods[f]==m]
    if HEAD(m) not in KEEP and (2 in modlevel[m]): emit(HEAD(m),SPDX+['//','// '+FOR[m],'#pragma once','',SYS]+includes(m)+['#include <buster/linker/%s.h>'%f.split('/')[-1][:-2] for f in own if f in KEEP and f!=HEAD(m)]+forwards(m))
    if 1 in modlevel[m]: emit(HEAD(m).replace('.h','_internal.h'),SPDX+['//','// What the files of `%s` share, and what its tests look at.'%m,'#pragma once','','#include <buster/linker/%s.h>'%m]+includes(m))
    for f in own:
        if f in KEEP or f.endswith('.h'): continue
        L=lead(f); 
        emit(f,L+['',SYS]+includes(m)+['#include <buster/linker/%s.h>'%x for x in linker if x in usesmod[m] and pos[x]>pos[m]]+(['#include <buster/linker/%s.h>'%m] if 2 in modlevel[m] or HEAD(m) in KEEP else [])+(['#include <buster/linker/%s_internal.h>'%m] if 1 in modlevel[m] else []))
open(OUT,'w').write('\n'.join(out)+'\n')
print('uses',{m:sorted(usesmod[m],key=lambda x:pos[x]) for m in linker})
