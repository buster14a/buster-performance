# system.py TREE WORK SYSUSE SYSROOT...: which of the system's headers each new file of the linker and its tests needs, by the names that it uses itself (system.json)
import sys,os,re,subprocess,json,glob,concurrent.futures as cf
TREE,W,SU=sys.argv[1:4]; ROOTS=sys.argv[4:]; os.chdir(TREE)
RES=subprocess.run(['clang','-print-resource-dir'],capture_output=True,text=True).stdout.strip()
F=['-Isrc','-fwrapv','-funsigned-char','-fno-strict-aliasing','-march=znver5','-DBUSTER_HOST_STATIC=1','-D_GNU_SOURCE','-w']
FEW='linux/filter.h linux/memfd.h linux/perf_event.h linux/seccomp.h sys/mount.h sys/signalfd.h sys/user.h'.split()   # those that few files need, which system.h leaves to them
ALL=re.findall(r'<(.*)>',open('src/buster/system.h').read())+['immintrin.h']+FEW
def names(h):   # what a public header declares or defines
    src=W+'/su/h.c'; p='#include <%s>\n'%h; out=set()
    r=subprocess.run(['clang','-x','c','-','-E','-dM','-D_GNU_SOURCE','-march=znver5'],input=p,capture_output=True,text=True)
    e=subprocess.run(['clang','-x','c','-','-E','-dM','-D_GNU_SOURCE','-march=znver5'],input='',capture_output=True,text=True)
    out|={l.split()[1].split('(')[0] for l in r.stdout.splitlines()}-{l.split()[1].split('(')[0] for l in e.stdout.splitlines()}
    a=subprocess.run(['clang','-x','c','-','-fsyntax-only','-D_GNU_SOURCE','-march=znver5','-Xclang','-ast-dump','-fno-color-diagnostics'],input=p,capture_output=True,text=True).stdout
    for l in a.splitlines():
        m=re.match(r'[|`]-(FunctionDecl|TypedefDecl|VarDecl|RecordDecl|EnumDecl) (.*)$',l)
        if m:
            x=m.group(2)
            if m.group(1) in('RecordDecl','EnumDecl'):
                y=re.search(r'(?:struct|union|enum) (\w+)(?: definition)?(?: [\w-]+-linkage)*$',x)
            else: y=re.search(r'(\w+) \'',x)
            if y: out.add(y.group(1))
        m=re.match(r'\| [|`]-EnumConstantDecl .* (\w+) \'',l)
        if m: out.add(m.group(1))
    return out
with cf.ThreadPoolExecutor(4) as ex: offers=dict(zip(ALL,ex.map(names,ALL)))
small=sorted(ALL,key=lambda h:len(offers[h]))
PREFER={'stat':'sys/stat.h','NULL':'stddef.h','size_t':'stddef.h','offsetof':'stddef.h','ssize_t':'sys/types.h','off_t':'sys/types.h','pid_t':'sys/types.h','mode_t':'sys/types.h','errno':'errno.h','iovec':'sys/uio.h','FILE':'stdio.h','stderr':'stdio.h','stdout':'stdio.h','timespec':'time.h','memcpy':'string.h','cpu_set_t':'sched.h','O_CREAT':'fcntl.h'}
BASE={'assert.h','stdbool.h','stddef.h','stdint.h'}
files=[f for f in sorted(glob.glob('src/buster/linker/*.[ch]')+glob.glob('src/tests/linker/*.[ch]')+glob.glob('src/tests/process.[ch]')+[f for t in ('call_graph','profile','parallel') for f in glob.glob('src/*/tools/dev/%s*.[ch]'%t)]) if f not in('src/tests/linker/client.c','src/tests/linker/daemon.c')]
missing={}
def of(f):
    x=['-x','c-header'] if f.endswith('.h') else []
    r=subprocess.run([SU,f]+x+F+['-include','src/buster/system.h']+[w for h in FEW for w in ('-include',h)]+['-resource-dir',RES],capture_output=True,text=True)
    hs=set(); un=set()
    for n in set(r.stdout.split()):
        h=PREFER.get(n) or next((h for h in small if n in offers[h]),None)
        if h: hs.add(h)
        elif not n.startswith('__builtin'): un.add(n)
    base=bool(hs&BASE); hs-=BASE
    if 'immintrin.h' in hs: hs.discard('immintrin.h'); hs.add('buster/isa.h')   # the only way to the vectors
    return f,(['buster/base.h'] if base else [])+sorted(h for h in hs if h.startswith('buster/'))+sorted(h for h in hs if not h.startswith('buster/')),un
with cf.ThreadPoolExecutor(4) as ex: res=list(ex.map(of,files))
json.dump({f:h for f,h,u in res},open(W+'/system.json','w'),indent=0)
print(len(res),'files;',sum(len(h) for f,h,u in res),'includes; names without a header:',sorted(set().union(*[u for f,h,u in res]))[:40])
