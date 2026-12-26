# units.py: every unit of the corpora, as (corpus, folder, flags, file)
import glob,subprocess,shlex
S='/tmp/claude-0/s/038137940478/scratchpad'; I=S+'/wf-inputs'; C=I+'/corpus'; M=C+'/libc/musl'; R=I+'/raddebugger/build'
def units(which=None):
    u=[]
    sq=['-w','-DSQLITE_THREADSAFE=0','-DSQLITE_OMIT_LOAD_EXTENSION','-I'+C+'/sqlite']
    u+=[('sqlite',C,sq,C+'/sqlite/'+f) for f in ('sqlite3.c','shell.c')]+[('sqlite',C,sq,S+'/step0/in/speedtest1.c')]
    lua=sorted(f for f in glob.glob(I+'/lua/src/*.c') if not f.endswith('luac.c')); u+=[('lua',C,['-w','-std=gnu99','-DLUA_COMPAT_5_3','-DLUA_USE_LINUX'],f) for f in lua]
    mus=['-w','-std=c99','-nostdinc','-ffreestanding','-D_XOPEN_SOURCE=700','-I'+M+'/arch/x86_64','-I'+M+'/arch/generic','-I'+C+'/musl-generated/obj/src/internal','-I'+M+'/src/include','-I'+M+'/src/internal','-I'+C+'/musl-generated/obj/include','-I'+M+'/include']
    u+=[('musl',C,mus,f) for f in sorted(glob.glob(M+'/src/**/*.c',recursive=True)) if '/x86_64/' in f or not any('/'+a+'/' in f for a in ('aarch64','arm','i386','loongarch64','m68k','microblaze','mips','mips64','mipsn32','or1k','powerpc','powerpc64','riscv32','riscv64','s390x','sh','x32','generic'))]
    u+=[('ctest',C,['-w'],f) for f in sorted(glob.glob(I+'/c-testsuite/tests/single-exec/*.c'))]
    rad=shlex.split(subprocess.run(['bash','-c','. %s/rad-flags.sh; printf "%%q " "${rad[@]}"'%S],capture_output=True,text=True).stdout)
    u+=[('rad',R,rad,f) for f in ('../src/raddbg/raddbg_main.c','../src/radbin/radbin_main.c','../src/linker/lnk.c')]
    return [x for x in u if which is None or x[0] in which]
