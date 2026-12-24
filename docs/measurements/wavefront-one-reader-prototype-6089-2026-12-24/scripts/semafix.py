#!/usr/bin/env python3
# semafix.py TREE LOG: the cells that wf_sema --check calls right now, in tests/wavefront/sema/known-opt.tsv
import re,sys,collections
T,L=sys.argv[1],sys.argv[2]; D=T+'/tests/wavefront/sema/'
def rows(f): return [l.rstrip('\n').split('\t') for l in open(f) if l.strip() and not l.startswith('//')]
base={}; 
for r in rows(D+'known.tsv'):
    for pl in r[5:]: base[r[2],r[3],pl]=(r[0],r[1])
head=[l for l in open(D+'known-opt.tsv') if l.startswith('//')]; opt=rows(D+'known-opt.tsv')
now=[]
for l in open(L):
    m=re.match(r'sema: (?:accepted|refused) right: ([^\t]*)\t(.*)\t([^\t]*): got ',l)
    if m: now.append(m.groups())
add=collections.OrderedDict(); gone=0
for k in now:
    hit=False
    for r in opt:
        if r[2]==k[0] and r[3]==k[1] and k[2] in r[5:]: r[5:]=[x for x in r[5:] if x!=k[2]]; hit=True; gone+=1
    if k in base: add.setdefault((base[k][0],base[k][1],k[0],k[1]),[]).append(k[2])
    elif not hit: print('not listed:',k)
opt=[r for r in opt if len(r)>5]+[[a,b,m,row,'right']+pl for (a,b,m,row),pl in add.items()]
open(D+'known-opt.tsv','w').write(''.join(head)+''.join('\t'.join(r)+'\n' for r in opt)); print(len(now),'right now,',gone,'places deleted,',sum(len(v) for v in add.values()),'added as right')
