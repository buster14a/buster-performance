# table.py TREE WORK: the builds that the linker's list of names is made from (table.txt), for `modules --table table.txt raw`. Each file that is no module is one of its own.
import sys,subprocess,re,os
TREE,W=sys.argv[1:3]
F='-fwrapv -funsigned-char'
units=[('compiler/%s'%u,'src/buster/app/%s.c'%f,F+' -DBUSTER_HOST_STATIC=1') for u,f in (('driver','main'),('link','main_unit_link'),('executable','main_unit_executable'),('dynamic','main_unit_dynamic'))]
units+=[('buster-ld','src/buster/app/ld.c',F),('buster-ldc','src/buster/app/ldc.c',F)]
units+=[('bench-'+b,'src/buster/tools/dev/%s_benchmark.c'%b,F+' -DBUSTER_HOST_STATIC=1 -DBUSTER_EXECUTABLE_UNIT') for b in 'lane write import link resolve floors'.split()]
T=open(TREE+'/src/buster/tools/ci/modules.txt').read().split('\n')
a=next(i for i,l in enumerate(T) if l.startswith('area base')); b=next(i for i,l in enumerate(T) if l.startswith('area compiler_base'))
units+=[('fuzz-'+e,'src/buster/app/main.c',F+' -DBUSTER_FUZZ_AVAILABLE=1 -DBUSTER_FUZZ_ENTRY=<tests/%s.c>'%e) for e in ('fuzz','fuzz_entry_override')]
flags=[]
for l in T[:a]:
    if re.match(r'(flags|switch|alone) ',l) or (flags and flags[-1].endswith('\\')): flags.append(l)
z=' '.join(flags[0:2]).replace('\\',' ').split()[2:]
area=[l for l in T[a:b] if re.match(r'(area|module|moves) ',l)]
known={f for l in area if l.startswith('module') for f in l.split()[2:]}
seen=[]
for n,f,x in units:
    r=subprocess.run(['clang','-MM']+z+x.split()+['-Isrc',f],cwd=TREE,capture_output=True,text=True)
    if r.returncode: sys.exit(r.stderr)
    for w in r.stdout.replace('\\\n',' ').split()[1:]:
        w=os.path.normpath(w)
        if w.startswith('src/') and w not in known and w not in seen and w!='src/buster/base_unity.c': seen.append(w)
tests=['module T_%s %s'%(re.sub(r'\.c$','',f[4:]).replace('/','.').replace('.h','_h'),f) for f in sorted(seen)]
open(W+'/table.txt','w').write('\n'.join(flags+['program %s %s @zen5 %s'%u for u in units]+area+['area tests']+tests+['outside src/buster/base_unity.c'])+'\n')
