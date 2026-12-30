#!/usr/bin/env python3
# census.py DRIVER LEVEL: second readings by -O0 and fallbacks, over the corpora
import subprocess,re,os,sys,collections
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/848741719886/scratchpad"; I="/tmp/wf-inputs"
exec(open(S+'/c4/cmpq.py').read().split("if flt:")[0].replace("base,new=[os.path.abspath(x) for x in sys.argv[1:3]]; which=sys.argv[3] if len(sys.argv)>3 else 'both'; flt=sys.argv[4] if len(sys.argv)>4 else ''",""))
D,L=sys.argv[1:3]
def one(u):
    r=subprocess.run([D,*u[2],'--wf-opt',L,'--opt-report','-c',u[3],'-o','/dev/null'],cwd=u[1],capture_output=True,text=True,errors='replace',timeout=120,env={**os.environ,'CEN':'1'}); return u,r.returncode,r.stderr
unread=collections.defaultdict(lambda:[0,0]); fb=collections.defaultdict(collections.Counter); chk=collections.defaultdict(lambda:[0,0,0,0]); fn=collections.defaultdict(lambda:[0,0]); ex={}
with ThreadPoolExecutor(4) as ex_:
    for u,rc,e in ex_.map(one,U):
        if rc: continue
        g=u[0].split('/')[0]; g=u[0] if g in('sqlite','rad') else g; g='samples' if g=='s' else g; last=[]
        for l in e.split('\n'):
            m=re.match(r'CENSUS unread (\S+)',l)
            if m: last.append(m[1]); continue
            m=re.match(r'CENSUS fn tokens=(\d+)',l)
            if m: fn[g][0]+=1; fn[g][1]+=int(m[1]); cur=int(m[1]); marks=set(last); last=[]; continue
            m=re.match(r'CENSUS check (\S+) built=(\d) unread=(\d) tokens=(\d+)',l)
            if m:
                b,t=int(m[2]),int(m[4]); chk[g][0 if b else 2]+=1; chk[g][1 if b else 3]+=t
                if b:
                    for x in marks: unread[x][0]+=1; unread[x][1]+=t; ex.setdefault(x,(u[0],m[1]))
                continue
            m=re.search(r"takes -O0's code: (.*)",l)
            if m: fb[re.sub(r"'.*?'","'..'",m[1])][g]+=1
print('group: functions read by B1 / tokens | read again though built / tokens | read because not built / tokens')
for g in sorted(fn): print('%-16s %6d %9d | %5d %8d %5.2f%% | %5d %8d'%(g,*fn[g],*chk[g][:2],100*chk[g][1]/max(1,fn[g][1]),*chk[g][2:]))
print('--- why built functions are read again'); 
for k,v in sorted(unread.items(),key=lambda x:-x[1][1]): print(k,v,ex[k])
print('--- fallbacks'); 
for k,v in sorted(fb.items(),key=lambda x:-sum(x[1].values())): print(sum(v.values()),k,dict(v))
