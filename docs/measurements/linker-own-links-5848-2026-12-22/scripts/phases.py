import sys,re,random,statistics as st
random.seed(1)
def tm(v): v=sorted(v); k=len(v)//10; return st.mean(v[k:len(v)-k])
A={};b=None
for l in open(sys.argv[1]):
    if l.startswith('@'): b=l.split()[2]; continue
    m=re.match(r'link-foreign: ([\d.]+) ms',l)
    if m: A.setdefault('TOTAL',{}).setdefault(b,[]).append(float(m[1])); continue
    m=re.match(r'  ([a-z\- ]+?)\s+([\d.]+) ms(.*)',l)
    if m:
        A.setdefault(m[1],{}).setdefault(b,[]).append(float(m[2]))
        for k,v in re.findall(r'([a-z+]+) ([\d.]+)(?= |$)',m[3]):
            if k not in('session','of'): A.setdefault(m[1]+'.'+k,{}).setdefault(b,[]).append(float(v))
base,*rest=sorted({b.rsplit('-',1)[0] for b in A['TOTAL']})
print('runs a file',len(next(iter(A['TOTAL'].values()))),'base',base,'others',rest)
for k,d in A.items():
    M=[tm(v) for b,v in d.items() if b.rsplit('-',1)[0]==base]; m=st.mean(M)
    if m<0.02: continue
    o=[]
    for r in rest:
        X=[tm(v) for b,v in d.items() if b.rsplit('-',1)[0]==r]; se=(st.variance(M)/len(M)+st.variance(X)/len(X))**.5; o.append(f'{r} {st.mean(X)-m:+.3f} ±{2*se:.3f} ({100*(st.mean(X)/m-1):+.1f}%)')
    print(f'{k:24}{m:8.3f}  ',' | '.join(o))
T=[x for b,v in A['resolve'].items() for x in v]
for a in [base]+rest:
    v=[x for b,u in A['resolve'].items() if b.rsplit('-',1)[0]==a for x in u]; print(a,'resolve fast (<7.0 ms):',round(100*sum(x<7.0 for x in v)/len(v),1),'% of',len(v),'quantiles',[round(q,2) for q in st.quantiles(v,n=10)])
