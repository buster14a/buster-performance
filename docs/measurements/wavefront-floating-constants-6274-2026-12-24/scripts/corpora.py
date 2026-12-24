#!/usr/bin/env python3
# corpora.py OUT NAME=DIR... : compiles every corpus with DIR/buster-wf-cc and DIR/buster-wf-opt -O2, and compares each with the first
import os,sys,subprocess,glob,filecmp,concurrent.futures as cf
I='/tmp/wf-inputs'; R='/tmp/w2'
out=sys.argv[1]; arms=[a.split('=') for a in sys.argv[2:]]
os.makedirs(I+'/raddebugger/build',exist_ok=True)
res=subprocess.check_output(['clang','-print-resource-dir'],text=True).strip()
ft=subprocess.run(['pkg-config','--cflags','freetype2'],capture_output=True,text=True).stdout.split()
rad=['-mcx16','-DBUILD_DEBUG=1','-D_GNU_SOURCE','-D_USE_MATH_DEFINES','-Dstrdup=_strdup','-Dgnu_printf=printf','-DLNX_WM_ICON=1','-DBUILD_GIT_HASH="5b0d5f6"','-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103','-nostdinc','-I../src','-I../local',*ft,'-isystem',res+'/include','-isystem','/usr/include/x86_64-linux-gnu','-isystem','/usr/include']
M=I+'/corpus/libc/musl'
mf=['-std=c99','-nostdinc','-ffreestanding','-D_XOPEN_SOURCE=700','-I'+M+'/arch/x86_64','-I'+M+'/arch/generic','-I'+I+'/corpus/musl-generated/obj/src/internal','-I'+M+'/src/include','-I'+M+'/src/internal','-I'+I+'/corpus/musl-generated/obj/include','-I'+M+'/include']
units=[]
for u in ['metagen/metagen_main','raddbg_server/raddbg_server_main','radbin/radbin_main','linker/lnk','raddbg/raddbg_main']: units.append(('rad','../src/'+u+'.c',rad,I+'/raddebugger/build'))
S=I+'/corpus/sqlite'
for f in ['sqlite3.c','shell.c']: units.append(('sqlite',S+'/'+f,['-I'+S,'-DSQLITE_THREADSAFE=0'],None))
for f in sorted(glob.glob(I+'/lua/src/*.c')): units.append(('lua',f,['-std=gnu99','-DLUA_COMPAT_5_3','-DLUA_USE_LINUX'],None))
for f in sorted(glob.glob(I+'/c-testsuite/tests/single-exec/*.c')): units.append(('ctest',f,[],None))
for f in sorted(glob.glob(R+'/tests/wavefront/values/*.c')):
    b=os.path.basename(f)
    if not b.endswith('_main.c') and b not in ('unity_a.c','unity_b.c','unity_c.c'): units.append(('values',f,['-std=c17'] if b=='asm_ident.c' else [],None))
seen=set()
for pat in ('/src/*/x86_64/*.c','/src/*/*.c'):
    for f in sorted(glob.glob(M+pat)):
        b=os.path.basename(f)
        if b not in seen: seen.add(b); units.append(('musl',f,mf,None))
def run(job):
    arm,d,comp,i=job
    g,src,fl,cwd=units[i]
    o='%s/%s/%s/%s'%(out,arm,comp,g); os.makedirs(o,exist_ok=True)
    ob=o+'/'+os.path.basename(src)[:-2]+'.o'
    if os.path.exists(ob): os.unlink(ob)
    r=subprocess.run([d+'/'+comp,'-w','-c','-O0' if comp.endswith('cc') else '-O2',*fl,src,'-o',ob],cwd=cwd or o,capture_output=True,text=True,env={'SOURCE_DATE_EPOCH':'1700000000','PATH':os.environ['PATH']})
    return (arm,comp,i,ob if r.returncode==0 else None,r.stderr[:300])
jobs=[(a,d,c,i) for i in range(len(units)) for c in ('buster-wf-cc','buster-wf-opt') for a,d in arms]
got={}
with cf.ThreadPoolExecutor(4) as ex:
    for arm,comp,i,ob,err in ex.map(run,jobs): got[arm,comp,i]=(ob,err)
first=arms[0][0]
for c in ('buster-wf-cc','buster-wf-opt'):
    for a,_ in arms:
        made=sum(1 for i in range(len(units)) if got[a,c,i][0]); print(c,a,'objects',made,'of',len(units))
    for a,_ in arms[1:]:
        bad=[]
        for i,u in enumerate(units):
            x,ex_=got[first,c,i]; y,ey=got[a,c,i]
            if (x is None)!=(y is None) or (x is None and ex_!=ey) or (x and not filecmp.cmp(x,y,shallow=False)): bad.append((u[0],os.path.basename(u[1]),ex_ if x is None else '',ey if y is None else ''))
        print(c,first,'vs',a,':',len(bad),'differ',bad[:12])
