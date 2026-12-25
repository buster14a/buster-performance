# same-objects.py BASE HEAD WORK LEVEL...: every corpus object from two drivers, byte for byte. Prints how many each made.
import os,sys,glob,subprocess,hashlib,shlex,concurrent.futures as cf
base,head,work,levels=sys.argv[1],sys.argv[2],sys.argv[3],sys.argv[4:]
os.environ['SOURCE_DATE_EPOCH']='1766600000'
for d in (base,head): assert os.access(d,os.X_OK),d
S='/tmp/claude-0/s/038137940478/scratchpad'; I=S+'/wf-inputs'; C=I+'/corpus'; M=C+'/libc/musl'; R=I+'/raddebugger/build'
units=[]
sq=['-w','-DSQLITE_THREADSAFE=0','-DSQLITE_OMIT_LOAD_EXTENSION','-I'+C+'/sqlite']
units+=[('sqlite',C,sq,C+'/sqlite/'+f) for f in ('sqlite3.c','shell.c')]
lua=sorted(f for f in glob.glob(I+'/lua/src/*.c') if not f.endswith('luac.c')); units+=[('lua',C,['-w','-std=gnu99','-DLUA_COMPAT_5_3','-DLUA_USE_LINUX'],f) for f in lua]
mus=['-w','-std=c99','-nostdinc','-ffreestanding','-D_XOPEN_SOURCE=700','-I'+M+'/arch/x86_64','-I'+M+'/arch/generic','-I'+C+'/musl-generated/obj/src/internal','-I'+M+'/src/include','-I'+M+'/src/internal','-I'+C+'/musl-generated/obj/include','-I'+M+'/include']
units+=[('musl',C,mus,f) for f in sorted(glob.glob(M+'/src/**/*.c',recursive=True)) if '/x86_64/' in f or not any('/'+a+'/' in f for a in ('aarch64','arm','i386','loongarch64','m68k','microblaze','mips','mips64','mipsn32','or1k','powerpc','powerpc64','riscv32','riscv64','s390x','sh','x32','generic'))]
units+=[('ctest',C,['-w'],f) for f in sorted(glob.glob(I+'/c-testsuite/tests/single-exec/*.c'))]
rad=shlex.split(subprocess.run(['bash','-c','. %s/rad-flags.sh; printf "%%q " "${rad[@]}"'%S],capture_output=True,text=True).stdout)
units+=[('rad',R,rad,f) for f in ('../src/raddbg/raddbg_main.c','../src/radbin/radbin_main.c','../src/linker/lnk.c')]
os.makedirs(work,exist_ok=True)
def one(j):
    r=once(j)
    for _ in range(4):
        if r[3][0]==r[3][1]: break
        r=once(j)
    return r  # RAD's sources have __TIME__ in them: a real difference stays
def once(j):
    i,(c,cwd,fl,f),lv=j; h=[]
    for a,d in (('b',base),('h',head)):
        o='%s/%s%d%s.o'%(work,a,i,lv.replace(' ','').replace('=','')); 
        if os.path.exists(o): os.remove(o)
        r=subprocess.run([d]+lv.split()+fl+['-c',f,'-o',o],cwd=cwd,capture_output=True,text=True)
        h.append((r.returncode, hashlib.sha256(open(o,'rb').read()).hexdigest() if os.path.exists(o) else None, len(r.stderr)))
        if os.path.exists(o): os.remove(o)
    return c,lv,f,h
T={}; bad=[]
with cf.ThreadPoolExecutor(4) as ex:
    for c,lv,f,(b,h) in ex.map(one,[(i,u,lv) for lv in levels for i,u in enumerate(units)]):
        t=T.setdefault((lv,c),[0,0,0,0]); t[0]+=1; t[1]+=b[1] is not None; t[2]+=h[1] is not None; t[3]+=b==h
        if b!=h: bad.append((lv,f,b,h))
for k,t in T.items(): print('%-20s %-7s units %5d  objects from base %5d, head %5d, same %5d'%(k[0],k[1],*t))
print('differ:',len(bad)); [print(x) for x in bad[:10]]
sys.exit(1 if bad else 0)
