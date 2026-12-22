import re,statistics as st
for n in 'hello sqlite3 shell lua33 musl1336 ctest220 raddbg radbin lnk'.split():
    d={}
    for l in open('raw/'+n+'.raw'):
        if not l.startswith('sample'): continue
        f=dict(x.split('=',1) for x in l.split() if '=' in x)
        lab=f.get('label') or f.get('arm') or f.get('var')
        d.setdefault((f['state'],lab,f['copy']),[]).append(int(f['wall_ns']))
    m={k:st.median(v) for k,v in d.items()}
    out=[n]
    for s in('self','other'):
        a=[m[s,'main',str(c)] for c in range(4)]; b=[m[s,'head',str(c)] for c in range(4)]
        out+= ['%s %.4f'%(s,sum(b)/sum(a)),'main %.3fms spread %.2f%% head-spread %.2f%%'%(sum(a)/4e6,100*(max(a)/min(a)-1),100*(max(b)/min(b)-1))]
    print(*out,sep=' | ')
