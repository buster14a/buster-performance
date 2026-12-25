import csv,statistics as st
R={}
for r in csv.reader(open('out.csv')):
    try: v=float(r[4])
    except: continue
    R.setdefault((r[1],r[6]),{}).setdefault((r[2],r[3]),[]).append(v)
P=['p0','p528','p1056','p1584','p2112','p2640','p3168','p3696']
for k,d in sorted(R.items()):
    for v in('head','nochk'):
        x=[100*(st.mean(d[p,v])/st.mean(d[p,'main'])-1) for p in P if (p,v) in d and (p,'main') in d]
        print(k,v,' '.join('%+.2f'%i for i in x),' mean %+.2f max %+.2f'%(st.mean(x),max(x)),'n',len(d['p0',v]))
