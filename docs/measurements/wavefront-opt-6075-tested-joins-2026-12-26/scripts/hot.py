import subprocess,re,collections,sys
T='/tmp/claude-0/s/038137940478/scratchpad/c75/'; drv,cnts,f,top=sys.argv[1],sys.argv[2].split(','),sys.argv[3],int(sys.argv[4])
S={}
for l in subprocess.run(['nm','-S',T+drv],capture_output=True,text=True).stdout.splitlines():
    p=l.split()
    if len(p)==4 and p[2] in 'tT': S[p[3]]=(int(p[0],16),int(p[1],16))
C=collections.Counter()
for g in cnts:
    for l in open(T+'st/%s.cnt'%g):
        a,c=l.split(); C[int(a,16)]+=int(c)
tot=sum(C.values()); s,n=S[f]
d=subprocess.run(['objdump','-d','--no-show-raw-insn','--start-address=%d'%s,'--stop-address=%d'%(s+n),T+drv],capture_output=True,text=True).stdout.splitlines()
rows=[(int(l.split(':')[0],16),l) for l in d if re.match(r'\s+[0-9a-f]+:',l)]
print(f,sum(C.get(a,0) for a,_ in rows),'%.2f%%'%(100*sum(C.get(a,0) for a,_ in rows)/tot),'calls',C[s])
B=[];cur=[]
for a,l in rows:
    if cur and C.get(cur[-1][0],0)!=C.get(a,0): B.append(cur); cur=[]
    cur.append((a,l))
B.append(cur)
for b in sorted(B,key=lambda b:-C.get(b[0][0],0)*len(b))[:top]:
    print('  %6d x %3d = %.2f%%  %s'%(C.get(b[0][0],0),len(b),100*C.get(b[0][0],0)*len(b)/tot,' | '.join(re.sub(r'\s+',' ',l.split(':',1)[1].strip())[:34] for a,l in b[:5])))
