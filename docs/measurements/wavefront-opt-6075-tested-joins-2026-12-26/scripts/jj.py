# jj.py OBJECT...: jumps whose target is only another jump, and constants that are put into a register and tested
import subprocess,sys,re
for o in sys.argv[1:]:
    A={}; order=[]
    for l in subprocess.run(['objdump','-d','--no-show-raw-insn',o],capture_output=True,text=True).stdout.splitlines():
        m=re.match(r'\s+([0-9a-f]+):\s+(\S+)\s*(.*)',l)
        if m: a=int(m[1],16); A[a]=(m[2],m[3]); order.append(a)
    n=jj=cj=0; tested=0; nxt={a:b for a,b in zip(order,order[1:])}
    for i,a in enumerate(order):
        op,arg=A[a]
        if op[0]=='j':
            m=re.match(r'([0-9a-f]+) <',arg)
            if m:
                n+=1; t=int(m[1],16)
                if t in A and A[t][0]=='jmp' and re.match(r'[0-9a-f]+ <',A[t][1]):
                    if op=='jmp': jj+=1
                    else: cj+=1
        m=re.match(r'\$0x[01],(%e\w+)$',arg)
        if op=='mov' and m:
            b=nxt.get(a); 
            if b and A[b][0]=='jmp':
                k=re.match(r'([0-9a-f]+) <',A[b][1]); b=int(k[1],16) if k else None
            if b in A and A[b][0]=='test' and A[b][1]==m[1]+','+m[1]: tested+=1
    print('%-12s %7d instructions, %6d jumps, %5d jmp->jmp, %5d jcc->jmp, %5d constants tested'%(o.split('/')[-1],len(order),n,jj,cj,tested))
