import subprocess,re,sys
R='.'  # run it in a checkout of buster
g=lambda *a:subprocess.run(['git','-C',R]+list(a),capture_output=True,text=True).stdout
def funcs(rev,p):
    out={}; name=None; buf=[]
    lines=g('show',rev+':'+p).split('\n'); i=0
    while i<len(lines):
        l=lines[i]
        m=re.match(r'^[A-Za-z_].*?\b(\w+)\(',l)
        if m and not l.rstrip().endswith(';') and not l.startswith('#') and not l.startswith('typedef'):
            j=i
            while j<len(lines) and lines[j]!='{' and not lines[j].rstrip().endswith(';'): j+=1
            if j<len(lines) and lines[j]=='{':
                k=j
                while k<len(lines) and lines[k]!='}': k+=1
                out[m.group(1)]='\n'.join(x for x in lines[i:k+1] if not x.strip().startswith('//')); i=k
        i+=1
    return out
def changed(a,b):
    r=set()
    for p in g('diff','--name-only',a,b,'--','src/buster/compiler','src/buster/app').split():
        A,B=funcs(a,p),funcs(b,p)
        r|={n for n in set(A)|set(B) if A.get(n)!=B.get(n)}
    return r
base,head,main,merged=sys.argv[1:5]
c=changed(base,head); m=changed(base,main); f=changed(main,merged)
print('C2 changes',len(c),'functions; main since then',len(m),'; both:',sorted(c&m)); print('C2 over the new main:',len(f),'; not the same set:',sorted(c^f))
same=0; diff=[]
for p in g('diff','--name-only',main,merged,'--','src/buster/compiler').split():
    H,M=funcs(head,p),funcs(merged,p)
    for n in f:
        if n in H or n in M:
            if H.get(n)==M.get(n): same+=1
            else: diff.append(n)
print('of these, with the same text on the timed head and the merged one:',same,'; different:',diff)
