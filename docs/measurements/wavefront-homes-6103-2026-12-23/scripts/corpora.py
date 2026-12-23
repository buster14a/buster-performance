# corpora.py DIR BASE HEAD: B1 alone on three more corpora, medians of four placements in millions of cycles
import json,sys,statistics as st,re
d,b,h=sys.argv[1:4]; P=(0,528,1056,1584)
def val(c,a,mode,pad,pas,ev):
    for l in open(f'{d}/{c}_{a}_{mode}_p{pad}_pass{pas}.json'):
        try: j=json.loads(l)
        except ValueError: continue
        if j.get('event','').startswith(ev): return float(j['counter-value'])
print('| Corpus | Arm | All | Finalize | B1 with finalize | Kernel, added | Instructions | Mispredicts |\n| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |')
for c,n in (('lua',"Lua, 33 units"),('raddbg','`raddbg_main.c`'),('musl','musl, 1,336 units')):
    r={}
    for a in(b,h):
        q=lambda f:st.median(f(p) for p in P)/1e6
        r[a]=(q(lambda p:val(c,a,'full',p,1,'cycles')),q(lambda p:val(c,a,'full',p,1,'cycles')-val(c,a,'skip_fin',p,1,'cycles')),q(lambda p:val(c,a,'full',p,1,'cycles')-val(c,a,'fe_only',p,1,'cycles')),q(lambda p:val(c,a,'full',p,2,'cycles')-val(c,a,'fe_only',p,2,'cycles')),q(lambda p:val(c,a,'full',p,1,'instructions')),q(lambda p:val(c,a,'full',p,1,'branch-misses')))
    f=lambda v:' | '.join('%.2f M'%x for x in v)
    print('| %s | `main` | %s |'%(n,f(r[b]))); print('| | Head | %s |'%f(r[h])); print('| | Ratio | %s |'%' | '.join('**%.3f**'%(y/x) for x,y in zip(r[b],r[h])))
