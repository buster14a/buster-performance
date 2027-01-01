# evaluate.py T K: medians of time.sh's and kinds.sh's outputs
import re,statistics as st,sys
T,K_=sys.argv[1:3]; B={'sqlite3':(18200,220),'raddbg':(131700,115),'lnk':None}
for p in B:
    v={}
    for m in 'ab':
        r=[]
        for i in range(1,12):
            t=open(f'{T}/{p}.{m}.{i}',errors='replace').read(); N=int(re.search(r': (\d+) tokens',t).group(1))
            r.append(tuple(map(float,re.search(r'WITH THE MARKS: ([\d.]+) instr/token, ([\d.]+) mis\w+/Ktoken, ([\d.]+) cyc',t).groups())))
        v[m]=[st.median(x[k] for x in r) for k in range(3)]; print(p,'without' if m=='a' else 'with','the handover: %.2f instr, %.1f mis/K, %.2f cycles a token'%tuple(v[m]),'(%.2f to %.2f)'%(min(x[2] for x in r),max(x[2] for x in r)))
    d=[v['b'][k]-v['a'][k] for k in range(3)]; C=d[2]*N/1e6
    print('  the handover: %.2f instr, %.1f mis/K, %.2f cycles a token = %.2f M cycles, %.1f M instr, %.0f K mis; %d tokens'%(d[0],d[1],d[2],C,d[0]*N/1e6,d[1]*N/1e6,N))
    if B[p]: print('  %.0f cycles for each of the %d of the budget; the limit is %d or %.2f M'%(C*1e6/B[p][0],B[p][0],B[p][1],B[p][0]*B[p][1]/1e6))
    K={}
    for i in range(1,6):
        for m in re.finditer(r' ([a-z= ]+?) (\d+)/(\d+)/(\d+) \((\d+)\)',open(f'{K_}/{p}.k.{i}').read().split(':',1)[1]): K.setdefault(m.group(1),[]).append(tuple(map(int,m.groups()[1:])))
    s=[0,0,0,0]
    for k,x in K.items():
        q=[st.median(y[j] for y in x) for j in range(4)]; s=[s[j]+q[j] for j in range(4)]; c,i,mi,n=q; print('    %-10s %6.3f M cycles %6.2f M instr %6.1f K mis %6d %s'%(k,c/1e6,i/1e6,mi/1e3,n,'%.0f each'%(c/n) if n else ''))
    print('    sum        %6.3f M cycles %6.2f M instr %6.1f K mis %6d'%(s[0]/1e6,s[1]/1e6,s[2]/1e3,s[3]))
    w=[float(re.search(r'([\d.]+) cycles/token',open(f'{K_}/{p}.warm.{m}').read()).group(1)) for m in 'ab']; print('    each chunk right after itself: %.2f and %.2f: %.2f M cycles'%(w[0],w[1],(w[1]-w[0])*N/1e6))
