# anl.py RAW: each arm's mean over its layouts of the trimmed mean of a layout's rounds, and the ratio with a 95% interval over layouts (Welch)
import sys,collections,math,statistics as st
D=collections.defaultdict(list)
for l in open(sys.argv[1]):
    w=l.split(); D[w[0],w[1]].append([int(x) for x in w[2:]])
def tm(v): v=sorted(v); n=len(v)//5; return st.mean(v[n:len(v)-n])
H=['wall_ns','minflt','cycles_u','cycles_k','insns_u','insns_k']; print('| Start | Counter | main | here | here / main - 1, 95% over layouts | layouts, spread of each |\n| --- | --- | ---: | ---: | ---: | --- |')
for s in '10':
    for i in range(1 if s=='1' else 6):
        T={a:[tm([r[i] for r in D[k]]) for k in sorted(D) if k[0].startswith(a) and k[1]==s] for a in ('lmain','lhead')}
        m,h=st.mean(T['lmain']),st.mean(T['lhead']); n=len(T['lmain']); e=2.02*math.sqrt(st.variance(T['lmain'])/n+st.variance(T['lhead'])/len(T['lhead']))/m
        print('| %s | %s | %.1f | %.1f | %+.2f%% [%+.2f, %+.2f] | %d, %.2f%% and %.2f%% |'%('posix_spawn' if s=='1' else 'with counters',H[i],m,h,100*(h/m-1),100*(h/m-1-e),100*(h/m-1+e),n,100*st.stdev(T['lmain'])/m,100*st.stdev(T['lhead'])/h))
