# ctunits.py BASE HEAD: instructions a unit of the c-testsuite takes with each driver (Pin), sorted by the difference
import sys,os,glob,subprocess,multiprocessing as mp
S=os.environ['S']; A,B=sys.argv[1:3]; W=S+'/ctu'; os.makedirs(W,exist_ok=True)
def cnt(d,u,o):
    subprocess.run([S+'/pin/kit/pin','-t',S+'/pin/tool/obj-intel64/bb.so','-o',o,'--',d,'-w','-c',u,'-o',o+'.o'],capture_output=True)
    n=0; bl=set()
    for r in open(o):
        x,k,b,m=r.split(); n+=int(k)*int(m); a=int(x,16)
        if int(m): bl.update(range(a>>6,(a+int(b)-1>>6)+1))
    return n,len(bl)
def one(u):
    w=mp.current_process()._identity[0]; n=os.path.basename(u)[:-2]
    return n,cnt(A,u,f'{W}/a{w}'),cnt(B,u,f'{W}/b{w}')
if __name__=='__main__':
    us=sorted(glob.glob('/tmp/wf-inputs/c-testsuite/tests/single-exec/*.c'))
    with mp.Pool(3) as p: r=p.map(one,us)
    a=sum(x[1][0] for x in r); b=sum(x[2][0] for x in r); la=sum(x[1][1] for x in r); lb=sum(x[2][1] for x in r)
    print(len(r),'units',a,b,f'{b/a:.4f}','lines',la,lb,f'{lb/la:.4f}')
    for x in sorted(r,key=lambda x:x[1][0]-x[2][0])[:12]: print(x[0],x[1],x[2],x[2][0]-x[1][0],f'{x[2][0]/x[1][0]:.4f}')
