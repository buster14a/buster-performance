import subprocess,glob,sys
from concurrent.futures import ThreadPoolExecutor
S='/tmp/claude-0/s/848741719886/scratchpad/'; I='/tmp/wf-inputs'
src=open(S+'c4/cmpq.py').read(); a=src.index('T=tempfile.mkdtemp'); sys.argv=['x',S+'bc',S+'bc','both']; g={}; exec(src[:a],g)
J=[(u,d) for u in g['U'] for d in (['buster-cc'],['buster-opt','--wf-opt','-O2'])]
def one(j):
    u,d=j; o='/dev/shm/dc-%d.o'%(hash((u[0],d[0]))&0xffffff)
    r=subprocess.run([S+'bc/'+d[0],*u[2],*d[1:],'-c',u[3],'-o',o],cwd=u[1],capture_output=True,timeout=120); subprocess.run(['rm','-f',o])
    return u[0],d[0],r.stderr.decode(errors='replace').count('wf_tag_scope_at: token')
with ThreadPoolExecutor(4) as ex: R=list(ex.map(one,J))
print(len(R),'compiles',sum(1 for r in R if r[2]),'with a wrong depth'); print([r for r in R if r[2]][:10])
