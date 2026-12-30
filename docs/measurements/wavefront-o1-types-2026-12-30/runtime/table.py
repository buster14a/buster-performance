# table.py: the run-time profile: for each program the ratio of medians at each placement and their median, in cycles and in time; from results/runs.*.tsv
import csv,statistics as st,collections,sys
d=collections.defaultdict(lambda:collections.defaultdict(list)); sched=0; n=0
for k in range(3):
    for r in csv.DictReader(open('results/runs.%d.tsv'%k),delimiter='\t'):
        for m in ('ns','cycles','insns'): d[r['task']][(m,k,r['build'])].append(int(r[m]))
        n+=1; sched+= r['ce']==r['cr'] and r['ie']==r['ir']
name={'mix1':'speedtest1','main':'speedtest1 (`main`, `-march=x86-64-v3`)','rad':'radbin'}
lim=lambda t:1.02 if t in('arithmetic','calls','closures','strings','tables') else 1.01
print('| Program | p0 | p1 | p2 | cycles | time | instructions | limit |'); print('| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |'); bad=0
for t in ('mix1','main','rad','arithmetic','calls','closures','strings','tables'):
    q=lambda m:[st.median(d[t][(m,k,'head')])/st.median(d[t][(m,k,'base')]) for k in range(3)]
    c,w,i=q('cycles'),q('ns'),q('insns'); ok=st.median(c)<=lim(t) and st.median(w)<=lim(t); bad+=not ok
    print('| %s | %s | **%.4f** | %.4f | %.4f | %.2f%s |'%(name.get(t,'lua-'+t),' | '.join('%.4f'%x for x in c),st.median(c),st.median(w),st.median(i),lim(t),'' if ok else ' OVER'))
print('%d runs, %d with all counters scheduled all the time, %d over the limit'%(n,sched,bad))
