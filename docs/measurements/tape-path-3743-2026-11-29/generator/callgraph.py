# callgraph.py FILE.ll: the cycles and indirect calls in a unit's IR (captured with -Xclang -disable-llvm-passes, as
# the repository's check-call-graph does).
import re,sys
sys.setrecursionlimit(100000)
src=open(sys.argv[1]).read()
graph={}; cur=None; indirect=[]
for line in src.split('\n'):
    m=re.match(r'define .*@([\w.]+)\(',line)
    if m: cur=m.group(1); graph[cur]=set(); continue
    if line.startswith('}'): cur=None; continue
    if cur:
        m=re.search(r'\b(?:call|invoke|callbr)\b.*@([\w.]+)\(',line)
        if m: graph[cur].add(m.group(1))
        elif re.search(r'\bcall\b[^@]*%[\w.]+\(',line) and 'asm' not in line: indirect.append(cur)
index={}; low={}; st=[]; on=set(); sccs=[]; n=[0]
def visit(v):
    index[v]=low[v]=n[0]; n[0]+=1; st.append(v); on.add(v)
    for w in graph.get(v,()):
        if w not in graph: continue
        if w not in index: visit(w); low[v]=min(low[v],low[w])
        elif w in on: low[v]=min(low[v],index[w])
    if low[v]==index[v]:
        c=[]
        while True:
            w=st.pop(); on.discard(w); c.append(w)
            if w==v: break
        if len(c)>1 or v in graph[v]: sccs.append(c)
for v in list(graph):
    if v not in index: visit(v)
print("functions",len(graph),"cycles",sccs,"indirect calls in",sorted(set(indirect)))
