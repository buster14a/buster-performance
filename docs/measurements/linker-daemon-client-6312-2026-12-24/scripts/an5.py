import sys,collections,random,statistics as st
D=collections.defaultdict(list)
for l in open(sys.argv[1]):
    w=l.split(); D[w[0],w[1]].append([int(x) for x in w[2:]])
def tm(v): v=sorted(v); n=len(v)//5; return st.mean(v[n:len(v)-n])
A=sorted({k[0].split('-')[0] for k in D}); K='0123'; H=['wall_us','minflt','cycles_u','cycles_k','insns_u','insns_k']
for s in '01':
    for i in range(6 if s=='0' else 1):
        T={(a,k):tm([r[i] for r in D[a+'-'+k,s]])/(1e3 if i==0 else 1) for a in A for k in K}
        print('fork+counters' if s=='0' else 'posix_spawn  ',H[i].ljust(9),' '.join('%s %.1f [%s]'%(a,st.mean(T[a,k] for k in K),' '.join('%.0f'%T[a,k] for k in K)) for a in A))
