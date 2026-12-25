# switches.py BASE PROGRAM VERSION...: every switch of 48 cases or more that ran, and its form in each version
import sys; S='/tmp/claude-0/s/038137940478/scratchpad'; sys.path.insert(0,S+'/step0')
from price import *
base,progs,vers=sys.argv[1],sys.argv[2].split(','),sys.argv[3:]
for prog in progs:
    exe,units,syms=load(base,prog); cost,jumps,total,*_=read_callgrind(base+'/cg.'+prog+'.1')
    D={v:{u.name:read_dump(v+'/'+u.name+'.dump',v+'/'+u.name+'.o') for u in units} for v in vers}; rows=[]; other=[0,0]
    for u in units:
        for k,f in enumerate(u.fns):
            c=count_fn(f,exe,cost,jumps,K)
            for b in f.order:
                if f.blocks[b][4]<49 or not c.ir[0]: continue
                n=(c.seg[b][0] if c.seg[b] else 0)
                def form(g): return 'table' if any(o.op==K['WF_MOP2_JMP_IND'] and o.where==b for o in g.ops) else 'tree'
                if n: rows.append((n,f.name,b,f.blocks[b][4]-1,form(f),[form(D[v][u.name][k]) for v in vers]))
    rows.sort(reverse=True); print(prog); [print('  %11d runs  %-28s block %4d  %3d cases  today: %s'%r[:5],dict(zip([os.path.basename(v) for v in vers],r[5])) if set(r[5])!={r[4]} else 'the same in every version') for r in rows[:9]]
