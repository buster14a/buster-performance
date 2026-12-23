# positions.py FILE: means over the 64 offsets in a cache line, from by-offset.tsv; and at how many offsets a loop takes over 1.5 times its best
import sys,statistics as st,collections as C
R=C.defaultdict(list); K=[]
for l in list(open(sys.argv[1]))[1:]:
    w=l.split(); R[w[0]].append([float(x) for x in w[2:]])
print('%-18s %8s %8s %6s %14s %6s   offsets over 1.5 times the best'%('ns an element','main','head','','head and nop',''))
for k in R:
    m,h,n=zip(*R[k]); s=lambda v:sum(x>1.5*min(v) for x in v)
    print('%-18s %8.4f %8.4f %6.3f %14.4f %6.3f   main %d, head %d, head and nop %d'%(k,st.mean(m),st.mean(h),st.mean(h)/st.mean(m),st.mean(n),st.mean(n)/st.mean(m),s(m),s(h),s(n)))
