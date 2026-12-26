# hot.py NAME FUNCTION MIN: the function's instructions with K cycles a round, those above MIN and their neighbours
import sys,subprocess,collections
n,fn,m=sys.argv[1],sys.argv[2],float(sys.argv[3]); B='/dev/shm/smp-%s/build/smp'%n; L=open('/dev/shm/smp-%s/s.all'%n).read().split('\n'); ms=float(L[0].split()[1]); A=collections.Counter(int(x,16) for x in L[1:] if x); N=sum(A.values()); u=ms*2600/N
r=subprocess.run(['objdump','-d','--no-show-raw-insn','--disassemble='+fn,B],capture_output=True,text=True).stdout.splitlines(); I=[]
for l in r:
    p=l.strip().split('\t')
    if len(p)>=2 and p[0].endswith(':'):
        try: I.append((int(p[0][:-1],16),p[1]))
        except ValueError: pass
c=[A[a]*u for a,_ in I]; show=set()
for k,x in enumerate(c):
    if x>=m: show|=set(range(max(0,k-2),min(len(I),k+2)))
last=None
for k in sorted(show):
    if last is not None and k!=last+1: print('      ...')
    print('%7.0f  %x: %s'%(c[k],I[k][0],I[k][1])); last=k
print('sum %.0f K, %d instructions'%(sum(c),len(I)))
