# itbatch.py BUILD ROW N: a trace of a batch of the first N files of ROW
import os,sys,subprocess,importlib.util
W=os.environ['WF_SCRATCH']; sp=importlib.util.spec_from_file_location('spmu',W+'/tools/spmu.py'); m=importlib.util.module_from_spec(sp); sp.loader.exec_module(m)
b,c,n=sys.argv[1:4]; fl,un,cwd=m.args(c); d=f'/dev/shm/it/d.{b}.{c}'; os.makedirs(d,exist_ok=True); o=f'/dev/shm/it/{b}.{c}'
un=un[::max(1,len(un)//int(n))][:int(n)]
p=subprocess.run([W+'/sde/kit/pinkit/pin','-t',W+'/pmu/obj-intel64/itrace.so','-o',o,'--',f'{W}/bin/{b}/buster-cc']+fl+un,cwd=cwd or d,capture_output=True,text=True); print(c,p.returncode,p.stderr[-200:],os.path.getsize(o)>>20,'MB')
