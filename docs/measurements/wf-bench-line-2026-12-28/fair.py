# Whom every fourth turn goes to: the comparison that joined first, or the one with the longest time since it joined or had a hold.
import random,statistics as st
import sim
def run(J,rule):
    n=len(J); left=[list(h) for _,_,h in J]; served=[t for t,_,_ in J]; gap=[0.0]*n; done=[None]*n
    order=sorted(range(n),key=lambda i:J[i][0]); t=0; i=0; line=[]; others=[]; turn=0; ask=None
    while i<n or line or others:
        while i<n and J[order[i]][0]<=t:
            j=order[i]; i+=1; (others if J[j][1]=='other' else line).append(j)
        if not line and not others: t=J[order[i]][0]; continue
        # exclusive.sh serves in order: the first in line asks after each of its holds, behind those who wait there
        if others and (ask is None or others[0][1]<=ask if isinstance(others[0],tuple) else True): j=others.pop(0)
        else:
            if turn%4==3: j=min(line,key=lambda j:J[j][0]) if rule=='joined' else min(line,key=lambda j:served[j])
            else: j=min(line,key=lambda j:(sum(left[j]),J[j][0]))
            turn+=1; line.remove(j)
        gap[j]=max(gap[j],t-served[j]); t+=left[j].pop(0)+.9; served[j]=t
        if left[j]: line.append(j)
        else: done[j]=t
    return [(J[k][1],(done[k]-J[k][0])/60,gap[k]/60) for k in range(n)]
for sw,ot in ((3.6,.2),(6,.3)):
    days=[sim.day(random.Random(s),6,1.0,sweeps=sw,other=ot) for s in range(150)]
    for rule in ('joined','unserved'):
        R=[r for d in days for r in run(d,rule)]; L=[r for r in R if r[0]=='linker']; S=[r for r in R if r[0][:2] in('cc','op')]
        q=lambda v,x:sorted(v)[int(x*(len(v)-1))]
        print('%.1f sweeps/h, fourth turn to %-9s linker ends median %.0f mean %.0f p90 %.0f max %.0f, longest time without a hold median %.0f p90 %.0f | sweeps mean %.1f p90 %.0f'%(sw,rule,q([x[1] for x in L],.5),st.mean(x[1] for x in L),q([x[1] for x in L],.9),max(x[1] for x in L),q([x[2] for x in L],.5),q([x[2] for x in L],.9),st.mean(x[1] for x in S),q([x[1] for x in S],.9)))
