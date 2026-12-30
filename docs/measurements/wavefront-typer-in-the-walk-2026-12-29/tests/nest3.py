import subprocess,sys,time
S='/tmp/claude-0/s/848741719886/scratchpad/'
F={'sizeof(1 + ..)':lambda x:'sizeof(1 + %s)'%x,'__is_constexpr':lambda x:'(sizeof(int) == sizeof(*(8 ? ((void*)((long)(%s) * 0l)) : (int*)8)))'%x,'extents':lambda x:'sizeof(char[%s ? 3 : 2])'%x}
for k,f in F.items():
    for d in sys.argv[1:]:
        r=[]
        for n in (4,8,12,16,20,24):
            x='n'
            for _ in range(n): x=f(x)
            open('/dev/shm/n3.c','w').write('int f(int n) { return sizeof(%s); }\n'%x); t=time.time()
            try: p=subprocess.run([S+d+'/buster-cc','-w','-c','/dev/shm/n3.c','-o','/dev/shm/n3.o'],timeout=10,capture_output=True); r.append('%.0f ms%s'%((time.time()-t)*1e3,'' if p.returncode==0 else ' refused'))
            except subprocess.TimeoutExpired: r.append('>10 s'); break
        print('%-16s %-4s'%(k,d),' | '.join(r))
