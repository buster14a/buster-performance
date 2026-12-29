import random,subprocess,os,tempfile
from concurrent.futures import ThreadPoolExecutor
R=random.Random(7); D=tempfile.mkdtemp(dir='/dev/shm'); V='abcd'
def e(): return R.choice(V) if R.random()<.7 else str(R.randint(1,9))
def block(d):
    o=[]
    for v in R.sample(V,R.randint(0,2)): o.append('long %s = %d;'%(v,R.randint(1,50)))
    for _ in range(R.randint(1,3)): o.append(st(d+1))
    return '{ '+' '.join(o)+' }'
def st(d):
    r=R.random()
    if d>3 or r<.35: return 's = s * 3 + %s;'%e() if R.random()<.7 else '%s += %s;'%(R.choice(V),e())
    if r<.6: return '{ int i%d = 0; do %s while (i%d++ < %d && (s += %s) | 1); }'%(d,block(d),d,R.randint(0,3),e())
    if r<.7: return 'for (int j%d = 0; j%d < 3; j%d += 1 + 0 * (s += %s)) %s'%(d,d,d,e(),block(d))
    if r<.8: return 'if (%s & 1) %s else %s'%(e(),block(d),block(d))
    if r<.9: return '{ int i%d = 0; do { %s if (%s & 1) continue; %s } while (i%d++ < 2 && (s += %s) | 1); }'%(d,st(d+1),e(),st(d+1),d,e())
    return block(d)
def go(k):
    u='int printf(const char *, ...); unsigned long s = 1; void f(long a, long b, long c, long d) { %s s = s * 7 + a + b * 3 + c * 5 + d * 9; } int main(void) { f(1,2,3,4); f(9,8,7,6); printf("%%lu", s); }'%' '.join(US[k])
    f=D+'/%d.c'%k; open(f,'w').write(u); v=[]
    for n,c in enumerate((['clang'],['/root/t4/d1/buster-cc'],['/root/t4/d1/buster-opt','--wf-opt','-O2'],['/root/t4/b25/buster-opt','--wf-opt','-O2'])):
        x=f+str(n); r=subprocess.run(c+['-w','-c',f,'-o',x+'.o'],capture_output=True,text=True)
        if r.returncode: v.append('NO'+r.stderr[:200]); continue
        subprocess.run(['clang',x+'.o','-o',x]); v.append(subprocess.run([x],capture_output=True,text=True).stdout)
    return v,u
US=[[st(0) for _ in range(3)] for _ in range(1200)]
with ThreadPoolExecutor(4) as x: r=list(x.map(go,range(1200)))
print('bad cc',sum(v[1]!=v[0] for v,_ in r),'opt',sum(v[2]!=v[0] for v,_ in r),'main opt',sum(v[3]!=v[0] for v,_ in r))
b=[(len(u),v,u) for v,u in r if v[1]!=v[0] or v[2]!=v[0]]
if b: print(min(b))
