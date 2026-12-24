import subprocess,bisect,re,sys
def load(b,c):
    t=[]
    for l in subprocess.run(['nm','-n',b],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==3 and p[1] in 'tTwWi': t.append((int(p[0],16),re.sub(r'\.(llvm\.)?\d+$','',p[2])))
    A=[x[0] for x in t]; r={}
    for l in open(c):
        a,k=l.split(); i=bisect.bisect_right(A,int(a,16))-1; r[t[i][1]]=r.get(t[i][1],0)+int(k)
    return r
a,b=load(sys.argv[1],sys.argv[2]),load(sys.argv[3],sys.argv[4]); T=(sum(a.values())+sum(b.values()))/2
print('samples',sum(a.values()),sum(b.values()))
pat=sys.argv[6] if len(sys.argv)>6 else '.'
for f in sorted(set(a)|set(b),key=lambda f:-abs(b.get(f,0)-a.get(f,0)))[:int(sys.argv[5])]:
    if re.search(pat,f): print(f'  {f:42}{a.get(f,0)/T:8.3%} {b.get(f,0)/T:8.3%} {(b.get(f,0)-a.get(f,0))/T:+8.3%}  +-{((a.get(f,0)+b.get(f,0))**.5)/T:.3%}')
