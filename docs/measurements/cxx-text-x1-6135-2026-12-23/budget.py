#!/usr/bin/env python3
"""The design's budget (docs/cxx-rust-frontends.md in buster) with X1's measured rows: X0's budget.py with its text, files and
index rows replaced by the medians of time.sh's outputs. usage: budget.py X0-RECORD DIRECTORY > budget.md"""
import glob,os,statistics as st,sys
x0,D=os.path.abspath(sys.argv[1])+'/budget/budget.py',sys.argv[2]
def read(p):
    d={}; cur=None
    for l in open(p):
        if l.startswith('= '): cur=tuple(l.split()[1:3]); d[cur]={}
        elif cur and l[0]!='#' and ',' in l: f=l.strip().split(','); d[cur][f[2]]=float(f[0])
    return d
text=[read(p) for p in glob.glob(D+'/text-*.txt')]; index=[read(p) for p in glob.glob(D+'/index-*.txt')]
def of(u,k): return st.median(t[u,'x1'][k] for t in text)/1e6
def row(u,k): return st.median(i[u,'index'][k]-i[u,'text'][k] for i in index)/1e6
g={'__name__':'x0','__file__':x0}
src=open(x0).read(); assert src.rstrip().endswith('\nmain()')
exec(compile(src.rstrip()[:-len('main()')],x0,'exec'),g)
old=g['rows']
def rows(unit,mode):
    r=old(unit,mode)
    # what a later step adds to the finished text stage is small: up to a tenth
    x=of(unit,'cycles:u'); r['Text to tape']=(x,x,1.1*x,True)
    x=of(unit,'cycles:k'); r['Files and start-up']=(x,0.9*x,1.1*x,True)
    x=0.0 if mode=='checked' else row(unit,'cycles:u'); r['Index']=(x,x,1.1*x,True)
    return r
g['rows']=rows
g['main']()
measured=[sum(c[0] for c in rows(u,'checked').values() if c[3]) for u in g['UNITS']]; total=[sum(c[0] for c in rows(u,'checked').values()) for u in g['UNITS']]
print(f"\nMeasured rows' share of the two default totals: {100*sum(measured)/sum(total):.0f}%")
