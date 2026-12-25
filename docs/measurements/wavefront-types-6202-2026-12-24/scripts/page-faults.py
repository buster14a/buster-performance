import subprocess,resource,sys,os
S='/tmp/claude-0/s/828884553907/scratchpad/'; I='/home/user/wf-inputs/'; L=I+'lua/src/'; M=I+'corpus/libc/musl/'; G=I+'corpus/musl-generated/obj/'
def flt(cmd):
    p=os.fork()
    if p==0:
        os.dup2(os.open('/dev/null',os.O_WRONLY),2); os.execv(cmd[0],cmd)
    _,st,ru=os.wait4(p,0); return ru.ru_minflt if st==0 else -1
lua=['-w','-std=gnu99','-DLUA_COMPAT_5_3','-DLUA_USE_LINUX','-c']
mu=['-w','-std=c99','-nostdinc','-ffreestanding','-D_XOPEN_SOURCE=700']+['-I'+x for x in (M+'arch/x86_64',M+'arch/generic',G+'src/internal',M+'src/include',M+'src/internal',G+'include',M+'include')]+['-c']
for name,f in [('lparser',lua+[L+'lparser.c']),('lctype',lua+[L+'lctype.c']),('lstrlib',lua+[L+'lstrlib.c']),('musl strlen',mu+[M+'src/string/strlen.c']),('musl printf',mu+[M+'src/stdio/vfprintf.c']),('musl pthread_create',mu+[M+'src/thread/pthread_create.c']),('musl getaddrinfo',mu+[M+'src/network/getaddrinfo.c']),('ctest 1',['-w','-c',I+'c-testsuite/tests/single-exec/00205.c'])]:
    print(name,[(b,[min(flt([S+b+'/buster-wf-'+d]+([] if d=='cc' else ['-O2'])+f+['-o','/dev/shm/f.o']) for _ in range(3)) for d in ('cc','opt')]) for b in sys.argv[1:]])
