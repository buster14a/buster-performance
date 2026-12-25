# corp.py BASE NEW: compiles each corpus with both drivers, compares objects and peak memory
import os,subprocess,sys,glob,resource,shutil
TAG=__import__("os").environ.get("TAG","")
S='/tmp/claude-0/s/244370798924/scratchpad'; I='/tmp/wf-inputs'; C=I+'/corpus'
rd=subprocess.check_output(['clang','-print-resource-dir'],text=True).strip()+'/include'
def musl():
    src=C+'/libc/musl/src'; seen=set(); out=[]
    subs=sorted(d for d in os.listdir(src) if os.path.isdir(f'{src}/{d}'))
    for p in ('x86_64',''):
        for d in subs:
            dd=f'{src}/{d}/{p}' if p else f'{src}/{d}'
            if os.path.isdir(dd):
                for f in sorted(os.listdir(dd)):
                    if f.endswith('.c') and f not in seen: seen.add(f); out.append(f'{dd}/{f}')
    return out
m=C+'/libc/musl'
mf=['-w','-std=c99','-nostdinc','-ffreestanding','-D_XOPEN_SOURCE=700',f'-I{m}/arch/x86_64',f'-I{m}/arch/generic',f'-I{C}/musl-generated/obj/src/internal',f'-I{m}/src/include',f'-I{m}/src/internal',f'-I{C}/musl-generated/obj/include',f'-I{m}/include']
h=['-w','-nostdinc','-isystem',C+'/headers/usr/lib/clang/23/include','-isystem',C+'/headers/usr/include','-D__NO_INLINE__']
rad=subprocess.check_output(['bash','-c',f'. {S}/radflags.sh; printf "%s\\n" "${{RF[@]}}"'],text=True).splitlines()
lua=[f for f in sorted(glob.glob(I+'/lua/src/*.c')) if os.path.basename(f) not in('luac.c',)]
ct=sorted(glob.glob(I+'/c-testsuite/tests/single-exec/*.c'))
N=int(os.environ.get("N","9"))
sets={
 'sqlite3':(h+['-I'+C+'/sqlite','-DSQLITE_THREADSAFE=0','-DSQLITE_OMIT_LOAD_EXTENSION=1'],[C+'/sqlite/sqlite3.c'],'.'),
 'shell':(h+['-I'+C+'/sqlite','-DSQLITE_THREADSAFE=0','-DSQLITE_OMIT_LOAD_EXTENSION=1'],[C+'/sqlite/shell.c'],'.'),
 'lapi':(h+['-DLUA_USE_POSIX'],[I+'/lua/src/lapi.c'],'.'),
 'lua33':(h+['-DLUA_USE_POSIX'],lua,'.'),
 'musl1336':(mf,musl(),'.'),
 'ctest220':(['-w'],ct,'.'),
 'raddbg':(['-w','-mcx16']+rad,['../src/raddbg/raddbg_main.c'],I+'/raddebugger/build'),
 'radbin':(['-w','-mcx16']+rad,['../src/radbin/radbin_main.c'],I+'/raddebugger/build'),
 'lnk':(['-w','-mcx16']+rad,['../src/linker/lnk.c'],I+'/raddebugger/build'),
}
def run(drv,fl,srcs,cwd,lvl,out,n):
    best=(1<<60,1<<60)
    shutil.rmtree(out,ignore_errors=True); os.makedirs(out)
    if cwd=='.': cwd=out
    cmd=[drv,lvl]+fl+['-c']+srcs+(['-o',out+'/x.o'] if len(srcs)==1 else [])
    for _ in range(n):
        p=os.fork()
        if p==0:
            f=os.open(out+'/log',os.O_WRONLY|os.O_CREAT|os.O_TRUNC); os.dup2(f,1); os.dup2(f,2); os.chdir(cwd if len(srcs)==1 else out); os.execv(drv,cmd)
        _,st,ru=os.wait4(p,0); best=(min(best[0],ru.ru_maxrss),min(best[1],ru.ru_minflt))
    return st>>8,best
def objs(d): return {f:open(d+'/'+f,'rb').read() for f in os.listdir(d) if f.endswith('.o')}
only=sys.argv[3].split(',') if len(sys.argv)>3 else list(sets)
for name in only:
    fl,srcs,cwd=sets[name]
    r=[run(sys.argv[k+1],fl,srcs,cwd,'-O2',f"{S}/o/{TAG}c{k}-{name}",N) for k in (0,1)]
    a,b=(objs(f"{S}/o/{TAG}c{k}-{name}") for k in (0,1))
    diff=[f for f in a if a[f]!=b.get(f)]
    print(f'{name:9} units {len(srcs):5} status {r[0][0]}/{r[1][0]} objects {len(a)}/{len(b)} differ {len(diff)} {diff[:4]} maxrss {r[0][1][0]} -> {r[1][1][0]} KB ({r[1][1][0]-r[0][1][0]:+}) faults {r[0][1][1]} -> {r[1][1][1]}',flush=True)
    if r[0][0] or r[1][0]: print(open(f'{S}/o/c1-{name}/log').read()[:300])
