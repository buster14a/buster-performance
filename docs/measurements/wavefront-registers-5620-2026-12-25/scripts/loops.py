# loops.py BASE VERSION PROGRAM...: the most that "a register for one loop" could still save on top of VERSION. For each value that is loaded from
# its slot, the loop without an executed call that saves most, as if a register were always free: its loads there less one for each entry.
import sys; S='/tmp/claude-0/s/038137940478/scratchpad'; sys.path.insert(0,S+'/step0')
from price import *
def loops_of(f):
    # natural loops by header; in a graph with more entries than one, what the back edges reach
    num={b:i for i,b in enumerate(f.rpo)}; out={}; pred=collections.defaultdict(list)
    for e,(s,t) in f.src.items(): pred[t].append(s)
    for e,(s,t) in f.src.items():
        if num.get(s,-1)>=num.get(t,1<<30):
            body=out.setdefault(t,{t}); todo=[s]
            while todo:
                x=todo.pop()
                if x not in body and num.get(x,-1)>num[t]: body.add(x); todo+=pred[x]
    return out,pred
def rpo(f):
    succ=collections.defaultdict(list)
    for e in sorted(f.src): succ[f.src[e][0]].append(f.src[e][1])
    seen=set(); order=[]; stack=[(f.entry,iter(succ[f.entry]))]; seen.add(f.entry)
    while stack:
        b,it=stack[-1]
        for t in it:
            if t not in seen: seen.add(t); stack.append((t,iter(succ[t]))); break
        else: order.append(b); stack.pop()
    return order[::-1]
base,ver=sys.argv[1:3]
for prog in sys.argv[3:]:
    exe,units,syms=load(base,prog); cost,jumps,total,*_=read_callgrind(base+'/cg.'+prog+'.1'); best_i=0; best_l=0; who=collections.Counter(); left=0
    for u in units:
        for g,f in zip(read_dump(ver+'/'+u.name+'.dump',ver+'/'+u.name+'.o'),u.fns):
            c=count_fn(f,exe,cost,jumps,K)
            if not c.ir[0]: continue
            f.rpo=rpo(f); loops,pred=loops_of(f); runs={b:(c.seg[b][0] if c.seg[b] else sum(c.edge.get(e,(0,0))[1] for e in c.blk_in.get(b,[]))) for b in f.order}
            called={b for b in f.order if len(c.seg[b])>1 and runs[b]}; loads=collections.defaultdict(collections.Counter); folds=collections.defaultdict(collections.Counter); calls=collections.Counter(); stores=collections.defaultdict(collections.Counter)
            for o in g.ops:
                w=o.where
                if not 0<=w<g.nb or not o.n: continue
                seg=c.seg[w]; k=min(calls[w],len(seg)-1); n=(seg[k] or 0) if seg else 0
                if o.op in c.CALLS: calls[w]+=1
                if o.cause==RELOAD: loads[o.val][w]+=n; left+=n
                elif o.kind=='p' and o.flags&0x40: folds[o.val][w]+=n
            for v in set(loads)|set(folds):
                bi=bl=0
                for h,body in loops.items():
                    if body&called: continue
                    entries=sum(c.edge.get(e,(0,0))[1] for e,(s,t) in f.src.items() if t==h and s not in body)
                    i=sum(n for b,n in loads[v].items() if b in body)-entries; l=i+sum(n for b,n in folds[v].items() if b in body)
                    bi=max(bi,i); bl=max(bl,l)
                best_i+=bi; best_l+=bl; who[f.name]+=bi
    print('%-15s loads from slots left %.2f%%; one loop could save at most %.2f%% of the instructions and %.2f%% loads'%(prog,100*left/total[0],100*best_i/total[0],100*best_l/total[0]),[(a,'%.2f'%(100*n/total[0])) for a,n in who.most_common(4)])
