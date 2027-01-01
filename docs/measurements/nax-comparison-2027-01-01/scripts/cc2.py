import json,subprocess,sys,os,shlex,concurrent.futures as f
drv,out=sys.argv[1],os.path.abspath(sys.argv[2]); os.makedirs(out+'/rt',exist_ok=True); os.makedirs(out+'/nax',exist_ok=True)
B='/home/user/buster/build/'
pre={'cc':[B+'buster-cc'],'opt':[B+'buster-opt','--wf-opt','-O2'],'strict':[B+'buster-opt','--wf-opt','-O2','--opt-strict']}[drv]
cmds=[]
for db in ('/home/user/naxlang/build/compile_commands.json','/home/user/naxlang/build-runtime/compile_commands.json'):
    for e in json.load(open(db)):
        a=shlex.split(e['command']); keep=[]; i=1; obj=a[a.index('-o')+1]
        while i<len(a):
            x=a[i]
            if x.startswith(('-D','-I')): keep.append(x)
            elif x=='-isystem': keep+= [x,a[i+1]]; i+=1
            elif x in('-o','-c','-MF','-MT'): i+=1 if x!='-c' else 0
            i+=1
        o=os.path.join(out,('rt/' if 'build-runtime' in db else 'nax/')+obj.replace('/','@'))
        cmds.append((e['file'],e['directory'],pre+['-w','-nostdinc','-isystem','/usr/include/x86_64-linux-musl','-isystem','/usr/lib/llvm-23/lib/clang/23/include']+keep+['-c',e['file'],'-o',o],o))
seen={}; 
for c in cmds: seen.setdefault(c[3],c)
def run(c):
    try: r=subprocess.run(c[2],cwd=c[1],capture_output=True,text=True,timeout=60)
    except subprocess.TimeoutExpired: return c[0],'TIMEOUT',''
    return c[0],r.returncode,(r.stderr or r.stdout).strip().split('\n')[0][:220]
with f.ThreadPoolExecutor(4) as ex: res=list(ex.map(run,seen.values()))
bad=[r for r in res if r[1]!=0]
print(drv,len(res),'files',len(bad),'refused')
for r in bad: print('  ',r[0].replace('/home/user/naxlang/nax/',''),r[1],r[2].replace('/home/user/naxlang/nax/',''))
