# Queue of the 9700X. Jobs are lists of holds (seconds). The lock serves requests in the order they were made.
import random,heapq,statistics as st,sys
CC=[[91,10],[95,12],[99],[47],[89,95,11],[97,33],[95,98,52],[47],[88],[96,14],[47],[45]]
OPT=[[86,35],[86,35],[95,75],[95,75,60],[86,35],[95,75,60]]
OPTFULL=[[76,76,90,99,71,96,91,88,75,64],[74,89,55,89,89,88,87,91,51]]
CCFULL=[[98,97,64]]
def day(rng,linkers=6,scale=1.0,sweeps=3.6,hours=11,other=.20,times=1):
    J=[]
    def pois(rate):
        t=0
        while True:
            t+=rng.expovariate(rate/3600)
            if t>hours*3600: return
            yield t
    for t in pois(sweeps):
        x=rng.random()
        if x<.55: J.append((t,'cc-sub',rng.choice(CC)))
        elif x<.60: J.append((t,'cc-full',rng.choice(CCFULL)))
        elif x<.92: J.append((t,'opt-sub',rng.choice(OPT)))
        else: J.append((t,'opt-full',rng.choice(OPTFULL)))
    for i in range(linkers): J.append((rng.uniform(0,hours*3600),'linker',[82.0*rng.uniform(.9,1.1) for _ in range(max(1,int(73*scale)))]))
    for i in range(times): J.append((rng.uniform(0,hours*3600),'times',[80.0]*30))
    for t in pois(other*3600/70): J.append((t,'other',[rng.uniform(40,100)]))
    return J
def run(J,policy,slots=1,share=4):
    # events: (time, seq, kind, job)
    n=len(J); left=[list(h) for _,_,h in J]; done=[None]*n; ev=[]; seq=0
    def push(t,k,j):
        nonlocal seq; seq+=1; heapq.heappush(ev,(t,seq,k,j))
    for i,(t,k,h) in enumerate(J): push(t,'arrive',i)
    lockq=[]; busy=False; gate={}; gq={}; line=[]; inlock=0; turn=0; tserve=0
    first=[None]*n
    def request(t,j): lockq.append(j)
    def feed(t):
        nonlocal inlock,turn
        while policy=='line' and inlock<slots and line:
            j=min(line,key=lambda j:J[j][0]) if share and turn%share==share-1 else min(line,key=lambda j:(sum(left[j]),J[j][0]))
            turn+=1; line.remove(j); inlock+=1; request(t,j)
    def serve(t):
        nonlocal busy
        if not busy and lockq:
            j=lockq.pop(0); busy=True
            if first[j] is None: first[j]=t
            push(t+left[j][0]+.9,'end',j)
    while ev:
        t,_,k,j=heapq.heappop(ev); kind=J[j][1]
        if k=='arrive' or k=='again':
            if kind=='other': request(t,j)
            elif policy=='line': line.append(j)
            elif 'sub' in kind or 'full' in kind:
                if k=='arrive' and gate.get(kind) is not None: gq.setdefault(kind,[]).append(j)
                else: gate[kind]=j; request(t,j)
            else: request(t,j)
        elif k=='end':
            busy=False; left[j].pop(0)
            if policy=='line' and kind!='other': inlock-=1
            if left[j]:
                push(t+(0 if policy=='line' else 1 if kind not in('linker','times') else 30),'again',j)
            else:
                done[j]=t
                if policy!='line' and kind in gate and gate[kind]==j:
                    q=gq.get(kind,[]); gate[kind]=None
                    if q: x=q.pop(0); gate[kind]=x; request(t,x)
        # events at the same instant first
        if not ev or ev[0][0]>t:
            feed(t); serve(t)
    return [(J[i][1],done[i]-J[i][0],sum(J[i][2])) for i in range(n)]
def table(name,runs):
    R={}
    for k,w,s in runs: R.setdefault('sweep' if k[:2] in('cc','op') and 'full' not in k else 'full sweep' if 'full' in k else k,[]).append(w/60)
    f=lambda v:'%4.0f /%4.0f /%4.0f'%(st.median(v),st.mean(v),sorted(v)[int(.9*len(v))])
    print('%-34s'%name,'  '.join('%s %s'%(k,f(R[k])) for k in('sweep','full sweep','linker','times','other') if k in R))
if __name__=='__main__':
    print('minutes from sending to finished: median / mean / 90th percentile')
    for lk,sc in ((6,1.0),(3,1.0),(6,.45),(0,1)):
        days=[day(random.Random(s),lk,sc) for s in range(200)]
        load=st.mean(sum(sum(h) for _,_,h in d)/39600 for d in days)
        print('== %d linker comparisons, %.0f%% of their time each, load %.2f'%(lk,100*sc,load))
        for name,p,kw in (('now','now',{}),('line, 1 request, 1 in 4 oldest','line',dict(slots=1,share=4)),('line, 2 requests, 1 in 4','line',dict(slots=2,share=4)),('line, 1 request, 1 in 8','line',dict(slots=1,share=8)),('line, 1 request, no share','line',dict(slots=1,share=0))):
            table(name,[r for d in days for r in run(d,p,**kw)])
