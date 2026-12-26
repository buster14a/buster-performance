# rss.py DRIVER...: peak memory in KiB and page faults of each corpus's run, one process, as the sweep runs it
import sys,subprocess,resource,os,glob,shutil
I='/tmp/claude-0/s/038137940478/scratchpad/wf-inputs'; M=I+'/corpus/libc/musl'; G=I+'/corpus/musl-generated/obj'; Q=I+'/corpus/sqlite'; R=I+'/raddebugger/build'
import re
src=open('/home/user/buster-6460/tools/wavefront/wf_corpora.h').read(); m=re.search(r'#define BUSTER_WF_CORPUS_RAD_FLAGS(.*?)\n\n',src,re.S).group(1); rad=[x.replace('\\"','"') for x in re.findall(r'"((?:[^"\\]|\\.)*)"',m)]; rad=[x for x in rad if x not in('-O0','-nostdinc')]
C={'sqlite3':(None,['-w','-c','-DSQLITE_THREADSAFE=0','-DSQLITE_OMIT_LOAD_EXTENSION','-I'+Q,Q+'/sqlite3.c']),'shell':(None,['-w','-c','-I'+Q,Q+'/shell.c']),
'lua33':(None,['-w','-std=gnu99','-DLUA_COMPAT_5_3','-DLUA_USE_LINUX','-c']+[f for f in sorted(glob.glob(I+'/lua/src/*.c')) if not f.endswith('luac.c')]),
'ctest220':(None,['-w','-c']+sorted(glob.glob(I+'/c-testsuite/tests/single-exec/*.c'))),
'musl':(None,['-w','-std=c99','-nostdinc','-ffreestanding','-D_XOPEN_SOURCE=700']+['-I'+x for x in (M+'/arch/x86_64',M+'/arch/generic',G+'/src/internal',M+'/src/include',M+'/src/internal',G+'/include',M+'/include')]+['-c']+sorted(glob.glob(M+'/src/**/*.c',recursive=True))),
'raddbg':(R,rad+['../src/raddbg/raddbg_main.c']),'radbin':(R,rad+['../src/radbin/radbin_main.c']),'lnk':(R,rad+['../src/linker/lnk.c'])}
D=sys.argv[1:]; print('%-9s'%'KiB',' '.join('%16s'%d.split('/')[-1] for d in D))
for c,(cwd,a) in C.items():
    row=[]
    for d in D:
        w='/dev/shm/rss'; shutil.rmtree(w,ignore_errors=True); os.makedirs(w)
        args=[d,'-O2']+a if cwd is None else [d,'-O2']+a+['-o',w+'/x.o']
        p=subprocess.Popen(args,cwd=cwd or w,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL); _,st,ru=os.wait4(p.pid,0); p.returncode=0; row.append('%9d %6d'%(ru.ru_maxrss,ru.ru_minflt)+('' if st==0 else '!'))
    print('%-9s'%c,' '.join('%16s'%x for x in row))
