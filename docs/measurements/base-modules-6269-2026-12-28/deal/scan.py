# scan.py TREE FROM TO: for each --deal number, each unit's parts by presplit --report (definitions' cost).
import sys,subprocess,re,os,concurrent.futures as f
tree,a,b=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
B=tree+'/build/cmake/znver5'; U=['main','main_unit_link','main_unit_executable','main_unit_dynamic']
O='--import 100 --anchor 24 --cohere 150000 --spread 2 --tests-optnone --report --deal'.split()
def one(j):
    n,u=j; d='/dev/shm/deal-%d-%s-%d'%(os.getpid(),u,n); os.makedirs(d,exist_ok=True)
    r=subprocess.run([B+'/codegen-tools/presplit','%s/CMakeFiles/buster_%s.dir/Develop/src/buster/app/%s.c.o'%(B,u,u),'8',d]+O+[str(n)],capture_output=True,text=True)
    subprocess.run(['rm','-rf',d]); assert r.returncode==0,r.stderr[-300:]
    return n,u,[int(x) for x in re.findall(r'part \d+: \d+ definitions, cost (\d+)',r.stderr)]
with f.ThreadPoolExecutor(4) as p:
    for n,u,c in p.map(one,[(n,u) for n in range(a,b) for u in U]): print(n,u,*c,flush=True)
