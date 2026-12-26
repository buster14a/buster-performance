import subprocess,sys,collections,concurrent.futures as cf,os,tempfile
sys.path.insert(0,'/tmp/claude-0/s/038137940478/scratchpad/step4'); from units import units
S='/tmp/claude-0/s/038137940478/scratchpad/step4/'
def one(u):
    c,cwd,fl,f=u; o=tempfile.mktemp(suffix='.o',dir='/dev/shm'); r=subprocess.run([S+sys.argv[1],'-O2']+fl+['-c',f,'-o',o],cwd=cwd,capture_output=True,text=True,errors='replace')
    try: os.unlink(o)
    except: pass
    t=[0]*5
    for l in r.stderr.split('\n'):
        p=l.split()
        if len(p)==6 and p[0]=='LV': t=[x+int(y) for x,y in zip(t,p[1:])]
    return c,r.returncode,t
T=collections.defaultdict(lambda:[0]*5); bad=0
with cf.ThreadPoolExecutor(4) as ex:
    for c,r,t in ex.map(one,units()): T[c]=[x+y for x,y in zip(T[c],t)]; bad+=r!=0
for c,t in T.items(): print('%-8s functions %6d, joined %6d (%.1f%%), blocks compared %7d, live values in them %8d, rows that differ %d'%(c,t[0],t[1],100*t[1]/max(1,t[0]),t[2],t[3],t[4]))
print('failed compiles',bad)
