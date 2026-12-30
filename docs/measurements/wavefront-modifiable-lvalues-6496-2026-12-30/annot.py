# annot.py EXE BB FN: the function's instructions with how often each ran
import sys,subprocess,re,collections
exe,bb,fn=sys.argv[1:4]; o=subprocess.run(['nm','-S',exe],capture_output=True,text=True).stdout
for l in o.split('\n'):
    p=l.split()
    if len(p)==4 and p[3]==fn: a=int(p[0],16); n=int(p[1],16)
cnt=collections.Counter(); ins=[]
d=subprocess.run(['objdump','-d','--no-show-raw-insn',f'--start-address={a}',f'--stop-address={a+n}',exe],capture_output=True,text=True).stdout
for l in d.split('\n'):
    m=re.match(r' *([0-9a-f]+):\t(.*)',l)
    if m: ins.append((int(m[1],16),m[2]))
idx={x[0]:i for i,x in enumerate(ins)}
for l in open(bb):
    q=l.split(); s=int(q[0],16)
    if s in idx:
        for i in range(idx[s],idx[s]+int(q[1])): cnt[i]+=int(q[3])
for i,(x,t) in enumerate(ins): print(f'{cnt[i]:8d} {x:x} {t[:90]}')
