# The line while comparisons from before it (`old`) ask exclusive.sh for themselves, 60 made-up days each. Minutes from sending to the end:
# median/mean/90th percentile.
import random,statistics as st
import sim,heapq
def run(J,policy,slots=1,share=4,late=False,turncost=0):
    n=len(J); left=[list(h) for _,_,h in J]; done=[None]*n; ev=[]; seq=0
    def push(t,k,j):
        nonlocal seq; seq+=1; heapq.heappush(ev,(t,seq,k,j))
    for i,(t,k,h) in enumerate(J): push(t,'arrive',i)
    lockq=[]; busy=False; gate={}; gq={}; line=[]; inlock=0; turn=0
    def pick():
        nonlocal turn
        j=min(line,key=lambda j:J[j][0]) if share and turn%share==share-1 else min(line,key=lambda j:(sum(left[j])+turncost*len(left[j]),J[j][0]))
        turn+=1; line.remove(j); return j
    def feed():
        nonlocal inlock
        k=slots
        if slots=='others': k=max(1,min(4,1+sum(1 for j in lockq if j!='S' and not inl(j))))
        while policy=='line' and inlock<k and (len(line)>(inlock if late else 0)):
            inlock+=1; lockq.append('S' if late else pick())
    def inl(j): return J[j][1] not in('other','old')
    def serve(t):
        nonlocal busy,inlock
        while not busy and lockq:
            j=lockq.pop(0)
            if j=='S':
                if not line: inlock-=1; continue
                j=pick()
            busy=True; push(t+left[j][0]+.9,'end',j)
    while ev:
        t,_,k,j=heapq.heappop(ev); kind=J[j][1]
        if k!='end':
            if kind in('other','old') : lockq.append(j)
            elif policy=='line': line.append(j)
            elif 'sub' in kind or 'full' in kind:
                if k=='arrive' and gate.get(kind) is not None: gq.setdefault(kind,[]).append(j)
                else: gate[kind]=j; lockq.append(j)
            else: lockq.append(j)
        else:
            busy=False; left[j].pop(0)
            if policy=='line' and inl(j): inlock-=1
            if left[j]: push(t+(0 if policy=='line' and inl(j) else 1 if kind not in('linker','times','old') else 1),'again',j)
            else:
                done[j]=t
                if policy!='line' and kind in gate and gate[kind]==j:
                    q=gq.get(kind,[]); gate[kind]=None
                    if q: x=q.pop(0); gate[kind]=x; lockq.append(x)
        if not ev or ev[0][0]>t: feed(); serve(t)
    return [(J[i][1],done[i]-J[i][0],sum(J[i][2])) for i in range(n)]
def day(rng,old,linkers,rate,other):
    J=sim.day(rng,linkers,.45,rate,8,other,1)
    for i in range(old): J.append((rng.uniform(0,60),'old',[82.0*rng.uniform(.9,1.1) for _ in range(rng.randint(30,70))]))
    return J
def table(name,runs):
    R={}
    for k,w,s in runs: R.setdefault('sweep' if k[:2] in('cc','op') and 'full' not in k else 'full sweep' if 'full' in k else k,[]).append(w/60)
    f=lambda v:'%4.0f/%4.0f/%4.0f'%(st.median(v),st.mean(v),sorted(v)[int(.9*len(v))])
    print('%-44s'%name,'  '.join('%s %s'%(k,f(R[k])) for k in('sweep','full sweep','linker','times','old','other') if k in R),' all %.0f'%st.mean(w/60 for k,w,s in runs))
def runp(J,c=1,share=4,cost=1.0):
    # Every comparison asks the lock itself. At a grant the line's first one has the hold, or the request passes if others wait and the line has had c holds since theirs.
    n=len(J); left=[list(h) for _,_,h in J]; done=[None]*n; ev=[]; seq=0; passes=0
    def push(t,k,j):
        nonlocal seq; seq+=1; heapq.heappush(ev,(t,seq,k,j))
    for i,(t,k,h) in enumerate(J): push(t,'arrive',i)
    inl=[J[i][1] not in('other','old') for i in range(n)]; q=[]; busy=False; turn=0; since=0; alive=set()
    def serve(t):
        nonlocal busy,turn,since,passes
        if busy or not q: return
        j=q.pop(0)
        if not inl[j]: since=0; busy=True; push(t+left[j][0]+.9,'end',(j,j)); return
        if j not in alive: serve(t); return
        if since>=c and any(not inl[x] for x in q): passes+=1; busy=True; push(t+cost,'pass',j); return
        w=[x for x in alive]
        x=min(w,key=lambda x:J[x][0]) if share and turn%share==share-1 else min(w,key=lambda x:(sum(left[x]),J[x][0]))
        turn+=1; since+=1; busy=True; push(t+left[x][0]+.9,'end',(j,x))
    while ev:
        t,_,k,j=heapq.heappop(ev)
        if k=='arrive':
            q.append(j); 
            if inl[j]: alive.add(j)
        elif k=='pass': busy=False; q.append(j)
        else:
            j,x=j; busy=False; left[x].pop(0)
            if not left[x]: done[x]=t; alive.discard(x)
            if inl[j]:
                if j in alive: q.append(j)
            elif left[j]: q.append(j)
        if not ev or ev[0][0]>t: serve(t)
    runp.passes=passes
    return [(J[i][1],done[i]-J[i][0],sum(J[i][2])) for i in range(n)]
for old,rate,other in ((5,4,.2),(5,6,.3),(2,6,.3),(0,6,.3),(0,6,.45)):
    days=[day(random.Random(s),old,2,rate,other) for s in range(60)]
    print('== %d comparisons from before the line, %d sweeps an hour, others %.0f%%'%(old,rate,100*other))
    table('line, 1 request (now)',[r for d in days for r in run(d,'line')])
    table('others + 1, at most 4, at the lock',[r for d in days for r in run(d,'line',slots='others',late=True)])
    table('2 requests',[r for d in days for r in run(d,'line',slots=2)])
    table('3 requests',[r for d in days for r in run(d,'line',slots=3)])
    for c in (1,2,99): table('each asks for the first, %s'%('no limit' if c==99 else 'at most %d of theirs in a row'%c),[r for d in days for r in runp(d,c)])
