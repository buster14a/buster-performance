#!/usr/bin/env python3
# class_tables.py: sections 2 and 6 of the page, from account.py's and patterns.py's output (table.txt, table-o0.txt, patterns.txt)
import re,collections
def cls(fn):
    d=collections.OrderedDict()
    for l in open(fn):
        m=re.match(r'^(.*?)\s{2,}([-+]?\d.*)$',l.rstrip())
        if m: d[m.group(1).strip()]=[float(x) for x in m.group(2).split()]
    return d
p=cls('table.txt'); o=cls('table-o0.txt'); N=['speedtest1','`arithmetic`','`calls`','`closures`','`strings`','`tables`']
h='| | '+' | '.join(N)+' |\n| --- |'+' ---: |'*6; H=lambda t: '| '+t+h[1:].replace(' ',' ',1) if False else h.replace('| |','| '+t+' |',1)
r=lambda n,v,f='{:,.0f}': '| %s | '%n+' | '.join(f.format(x) for x in v)+' |'
out=['@@CLASSES',H('M instructions'),r('ours',p['opt']),r('LLVM back end alone (`be`)',p['be']),r('**extra**',p['excess'],'**{:,.0f}**')]
for k,n in (('stack loads and stores','Stack loads and stores'),('register copies','Register copies'),('lea','`lea`'),('sign and zero extensions','Sign and zero extensions'),('constants into registers','Constants into registers'),('compares, tests, setcc','Compares, tests, `setcc`'),('other loads and stores','Other loads and stores')): out.append(r(n,p[k]))
out.append(r('Jumps, calls, pushes, pops',[a+b for a,b in zip(p['jumps'],p['calls, returns, push, pop'])])); out.append(r('Arithmetic and the rest',[a+b for a,b in zip(p['arithmetic'],p['other'])]))
out.append(r('Share of the extra to cut for 1.10x of `be`',[100*(a-1.1*b)/c for a,b,c in zip(p['opt'],p['be'],p['excess'])],'{:.0f}%'))
q=cls('patterns.txt'); out+=['\n@@PATTERNS',H('M instructions of ours')]
for k,n in (('B: vector stack moves in runs of 8+','buster#6074: moves of stale `double` values'),('E: set, widen, test before a jump','buster#6075: set, widen and test before a jump'),('E: a constant that is tested','buster#6075: a constant that is tested'),('D: of them, to a short test','buster#6076: jumps back to a short loop test')): out.append(r(n,q[k],'{:,.1f}'))
out.append(r('buster#6065: label tables rebuilt at each call',p['A label table'],'{:,.1f}')); out.append(r('buster#5772: frame set-up',p['C frame set-up'],'{:,.1f}'))
g=lambda t,n: [(x-a-b)/y for x,a,b,y in zip(t[n],t['stack loads and stores'],t['register copies'],t['be'])]
out+=['\n@@DESIGN3',h,r("`-O0`'s operations, perfect allocator",g(o,'o0'),'{:.2f}'),r("B1's code, the same allocator",g(p,'opt'),'{:.2f}'),r('ours today',[a/b for a,b in zip(p['opt'],p['be'])],'{:.2f}')]
open('classes.md','w').write('\n'.join(out)+'\n'); print('\n'.join(out))
