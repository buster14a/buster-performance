# faults.py N: N single planted faults of each kind at random places of sqlite3.c and lvm.c, in the prototype: does B2's checker find each one that changes the code?
import os,random,subprocess,sys,hashlib,concurrent.futures as cf
S='/tmp/claude-0/s/038137940478/scratchpad'; Q=S+'/wf-inputs/corpus/sqlite'; L=S+'/wf-inputs/lua/src'
U={'sqlite3.c':['-w','-DSQLITE_THREADSAFE=0','-DSQLITE_OMIT_LOAD_EXTENSION','-I'+Q,'-c',Q+'/sqlite3.c'],'lvm.c':['-w','-std=gnu99','-DLUA_COMPAT_5_3','-DLUA_USE_POSIX','-c',L+'/lvm.c']}
E=dict(os.environ,WF_PROTO=sys.argv[2] if len(sys.argv)>2 else '34u',WF_PROTO_CALLS='0.25',WF_PROTO_LEAVE=sys.argv[3] if len(sys.argv)>3 else 'nxm',WF_PROTO_OPEN='0.25')
def run(u,k,at,log=False):
    o='/dev/shm/fault.%s.%s.%d.o'%(u,k,at); e=dict(E,WF_PROTO_FAULT=k,WF_PROTO_FAULT_AT=str(at)); e.update({'WF_PROTO_FAULT_LOG':'1'} if log else {})
    r=subprocess.run([S+'/step0/opt-fault','-O2','--opt-verify']+U[u]+['-o',o],env=e,capture_output=True,text=True); h=hashlib.sha256(open(o,'rb').read()).hexdigest() if os.path.exists(o) else ''
    if os.path.exists(o): os.remove(o)
    return r.returncode,h,r.stderr
random.seed(5620); K={'s':"a store at a block's start left out",'d':'a store behind a definition left out','c':'a register taken for full behind a call','e':"a load at a block's end left out",'k':'a copy kept when its register is written'}
with cf.ThreadPoolExecutor(4) as ex:
    for u in U:
        base=run(u,'-',0); assert base[0]==0
        for k in K:
            n=run(u,k,0,True)[2].count('@'); at=sorted(random.sample(range(1,n+1),min(n,int(sys.argv[1])))); r=list(ex.map(lambda a:run(u,k,a),at))
            found=sum(x[0]!=0 for x in r); same=sum(x[0]==0 and x[1]==base[1] for x in r); lost=[a for a,x in zip(at,r) if x[0]==0 and x[1]!=base[1]]
            print('%-10s %-42s %5d places, %3d tried: %3d found, %3d change nothing, %d missed %s'%(u,K[k],n,len(at),found,same,len(lost),lost[:6]),flush=True)
