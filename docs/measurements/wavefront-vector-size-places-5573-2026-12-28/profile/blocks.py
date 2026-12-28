import subprocess,re,sys,collections,glob,os
import sys; S=sys.argv.pop(1)+'/' # holds wf-inputs, and pgo/base and pgo/head, built with -fprofile-generate; I=S+'wf-inputs/'; C=I+'corpus/'
lua=[f for f in sorted(glob.glob(I+'lua/src/*.c')) if not f.endswith('/luac.c')]
seen={}
for f in sorted(glob.glob(C+'libc/musl/src/*/x86_64/*.c'))+sorted(glob.glob(C+'libc/musl/src/*/*.c')): seen.setdefault(os.path.basename(f),f)
M=C+'libc/musl/'
cmd={'lua33':['-w','-std=gnu99','-DLUA_COMPAT_5_3','-DLUA_USE_LINUX','-c']+lua,
'sqlite3':['-w','-c','-DSQLITE_THREADSAFE=0','-DSQLITE_OMIT_LOAD_EXTENSION','-I'+C+'sqlite',C+'sqlite/sqlite3.c'],
'musl':['-w','-std=c99','-nostdinc','-ffreestanding','-D_XOPEN_SOURCE=700']+['-I'+x for x in (M+'arch/x86_64',M+'arch/generic',C+'musl-generated/obj/src/internal',M+'src/include',M+'src/internal',C+'musl-generated/obj/include',M+'include')]+['-c']+list(seen.values())}
def load(b,u):
    d=f'/dev/shm/pg-{b}-{u}'; os.makedirs(d,exist_ok=True); raw=d+'/x.profraw'
    if os.path.exists(raw): os.remove(raw)
    r=subprocess.run([S+'pgo/'+b]+cmd[u],cwd=d,env={**os.environ,'LLVM_PROFILE_FILE':raw},capture_output=True,text=True)
    assert os.path.exists(raw),r.stderr[-300:]
    subprocess.run(['/usr/lib/llvm-23/bin/llvm-profdata','merge','-o',d+'/x.pd',raw],check=True)
    t=subprocess.run(['/usr/lib/llvm-23/bin/llvm-profdata','show','--all-functions','--counts',d+'/x.pd'],capture_output=True,text=True).stdout
    c=collections.Counter(); f=None
    for l in t.splitlines():
        m=re.match(r'  (\S.*):$',l)
        if m and m[1]!='Counters': f=re.sub(r'^.*[;:]','',m[1]); continue
        m=re.match(r'\s+Block counts: \[(.*)\]',l)
        if m and f: c[f]+=sum(int(x) for x in m[1].split(',') if x.strip())
    subprocess.run(['rm','-rf',d]); return c,r.returncode
for u in sys.argv[1:]:
    (A,ra),(B,rb)=load('base',u),load('head',u); ta,tb=sum(A.values()),sum(B.values())
    print(f'{u}: rc {ra},{rb} blocks {ta} -> {tb} ({100*(tb/ta-1):+.3f}%)')
    k=sorted(set(A)|set(B),key=lambda f:-abs(B[f]-A[f]))
    for f in k[:16]: print('   ',f,B[f]-A[f],'of',A[f])
