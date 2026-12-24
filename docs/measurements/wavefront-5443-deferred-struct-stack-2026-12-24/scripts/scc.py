import re,sys,collections
sys.setrecursionlimit(100000)
def load(f):
    defs={};cur=None
    for l in open(f):
        if l.startswith('define'):
            cur=re.search(r'@([\w.$]+)\(',l).group(1);defs[cur]=collections.Counter()
        elif l.startswith('}'):cur=None
        elif cur and ('call ' in l or 'invoke ' in l):
            m=re.search(r'\bcall\b[^@"]*@([\w.$]+)\(',l)
            if m: defs[cur][m.group(1)]+=1
    return {k:collections.Counter({c:n for c,n in v.items() if c in defs}) for k,v in defs.items()}
def scc(g,rm=()):
    idx={};low={};st=[];on=set();out=[];n=[0]
    def v(a):
        idx[a]=low[a]=n[0];n[0]+=1;st.append(a);on.add(a)
        for b in g[a]:
            if b in rm or b not in g: continue
            if b not in idx: v(b);low[a]=min(low[a],low[b])
            elif b in on: low[a]=min(low[a],idx[b])
        if low[a]==idx[a]:
            c=[]
            while 1:
                w=st.pop();on.discard(w);c.append(w)
                if w==a:break
            if len(c)>1 or a in g[a]: out.append(c)
    for a in g:
        if a not in idx and a not in rm: v(a)
    return sorted(out,key=len,reverse=True)
if __name__=='__main__':
    g=load(sys.argv[1]);rm=set(sys.argv[2].split(',')) if len(sys.argv)>2 else set()
    for c in scc(g,rm):
        s=set(c);e=sum(1 for a in c for b in g[a] if b in s)
        print(len(c),'functions',e,'edges',sorted(c) if len(c)<400 else '')
