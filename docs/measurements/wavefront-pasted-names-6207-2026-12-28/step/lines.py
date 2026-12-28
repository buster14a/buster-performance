# lines.py FUNC BIN1 CNT1 BIN2 CNT2 : instructions run in FUNC by the text of the source line (innermost frame), and the change
import subprocess,sys,collections,re
fn=sys.argv[1]
def run(b,c):
    syms=[l.split() for l in subprocess.run(['nm','-n',b],capture_output=True,text=True).stdout.splitlines() if len(l.split())==3]
    a=[(int(x[0],16),x[2]) for x in syms if x[1] in 'tTwW']; r=None
    for i,(ad,n) in enumerate(a):
        if n==fn: r=(ad,a[i+1][0])
    cnt=[(int(l.split()[0],16),int(l.split()[1])) for l in open(c)]; cnt=[x for x in cnt if r[0]<=x[0]<r[1]]
    o=subprocess.run(['llvm-symbolizer' if subprocess.run(['which','llvm-symbolizer'],capture_output=True).returncode==0 else 'llvm-symbolizer-23','--obj='+b,'--output-style=GNU','--no-inlines'],input="\n".join(hex(x[0]) for x in cnt),capture_output=True,text=True).stdout.split("\n")
    L=[l for l in o if re.search(r':\d+',l)]; d=collections.Counter(); cache={}
    for (ad,n),l in zip(cnt,L):
        f,ln=l.split(" ")[0].rsplit(":",1); 
        if f not in cache: cache[f]=open(f).read().split("\n") if f.startswith("/") else []
        t=cache[f][int(ln)-1].strip()[:110] if cache[f] and ln.isdigit() and int(ln)>0 else l; d[t]+=n
    return d
A=run(sys.argv[2],sys.argv[3]); B=run(sys.argv[4],sys.argv[5]); print(fn,sum(A.values()),sum(B.values()))
for t in sorted(set(A)|set(B),key=lambda t:-abs(B[t]-A[t]))[:34]: print(f"{A[t]:8} {B[t]:8} {B[t]-A[t]:+7}  {t}")
