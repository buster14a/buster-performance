# ct.py OBJECT: which functions test a constant that they just made
import subprocess,sys,re,collections
A={}; order=[]; fn={}; cur=''
for l in subprocess.run(['objdump','-d','--no-show-raw-insn',sys.argv[1]],capture_output=True,text=True).stdout.splitlines():
    m=re.match(r'[0-9a-f]+ <(.*)>:',l)
    if m: cur=m[1]; continue
    m=re.match(r'\s+([0-9a-f]+):\s+(\S+)\s*(.*)',l)
    if m: a=int(m[1],16); A[a]=(m[2],m[3]); order.append(a); fn[a]=cur
nxt=dict(zip(order,order[1:])); C=collections.Counter()
for a in order:
    op,arg=A[a]; m=re.match(r'\$0x[01],(%e\w+)$',arg)
    if op=='mov' and m:
        b=nxt.get(a)
        if b and A[b][0]=='jmp':
            k=re.match(r'([0-9a-f]+) <',A[b][1]); b=int(k[1],16) if k else None
        if b in A and A[b]==('test',m[1]+','+m[1]): C[fn[a]]+=1
print(len(C),'functions'); print(C.most_common(int(sys.argv[2])))
