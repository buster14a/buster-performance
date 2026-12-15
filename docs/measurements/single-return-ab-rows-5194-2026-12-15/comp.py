import json, subprocess, shlex, os, sys, concurrent.futures as cf
S='/tmp/claude-0/s/491245886606/scratchpad/dis'
cmds=json.load(open('/home/user/buster/build/cmake/native/Release/compile_commands.json'))
jobs=[]
for e in cmds:
    name=os.path.basename(e['file'])[:-2]
    for tag,root in (('main','/home/user/buster'),('pr','/home/user/wt-pr')):
        a=shlex.split(e['command']) if 'command' in e else e['arguments']
        a=[x.replace('/home/user/buster/src', root+'/src').replace('/home/user/buster/include', root+'/include') for x in a]
        i=a.index('-o'); a[i+1]=f'{S}/{name}.{tag}.o'
        a=[x.replace(e['file'], e['file'].replace('/home/user/buster',root)) for x in a]
        jobs.append((a,e['directory']))
def run(j):
    r=subprocess.run(j[0],cwd=j[1],capture_output=True,text=True)
    return r.returncode, j[0][-1], r.stderr[-300:]
with cf.ThreadPoolExecutor(4) as ex:
    for rc,f,err in ex.map(run,jobs):
        if rc: print(rc,f,err)
