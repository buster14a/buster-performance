# samefn.py A B FN...: whether functions have the same instructions in two executables, addresses of other things aside
import subprocess,sys,re,hashlib
def dis(b):
    out=subprocess.run(['llvm-objdump','-d','--no-show-raw-insn','--no-leading-addr',b],capture_output=True,text=True).stdout
    F={};cur=None
    for l in out.split('\n'):
        m=re.match(r'^(?:[0-9a-f]+ )?<([^>]+)>:$',l)
        if m: cur=m.group(1); F[cur]=[]; continue
        if cur and l.strip():
            l=re.sub(r'0x[0-9a-f]+\(%rip\)','X(%rip)',l); l=re.sub(r'-?0x[0-9a-f]+ <','<',l); l=re.sub(r'#.*','',l); l=re.sub(r'<([^>+]+)\+0x[0-9a-f]+>',lambda m:'<%s+>'%m.group(1),l); l=re.sub(r'\$0x[4-9][0-9a-f]{5}\b','$ADDR',l); l=re.sub(r'0x[4-9][0-9a-f]{5}\(','ADDR(',l)
            F[cur].append(l.strip())
    return F
A,B=dis(sys.argv[1]),dis(sys.argv[2])
if len(sys.argv)>3:
    for f in sys.argv[3:]: print('%-28s %s  %d instructions'%(f,'same' if A.get(f)==B.get(f) else 'DIFFERENT',len(A.get(f,[]))))
d=[f for f in A if f in B and A[f]!=B[f]]; print(len(A),'functions,',len(d),'changed:',sorted(d)[:40]); print('only in A:',sorted(set(A)-set(B))[:20]); print('only in B:',sorted(set(B)-set(A))[:30])
