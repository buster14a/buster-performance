import json,shlex,subprocess,time
S='/tmp/claude-0/s/926963008769/scratchpad/self/'; cmds={}
for e in json.load(open('/home/user/naxlang/build/compile_commands.json')):
    a=shlex.split(e['command']); o=a[a.index('-o')+1]
    if ('/src/' in e['file'] or '/utils/' in e['file']) and o.startswith('CMakeFiles/nax'): cmds[o]=([x for x in a if x.startswith(('-D','-I'))],e['file'],e['directory'])
I=['-w','-nostdinc','-isystem','/usr/include/x86_64-linux-musl','-isystem','/usr/lib/llvm-23/lib/clang/23/include']
B='/home/user/buster/build/'
for n,c in (('buster-cc',[B+'buster-cc']),('buster-opt -O2',[B+'buster-opt','--wf-opt','-O2']),('clang -O0',['clang','-O0']),('clang -O2',['clang','-O2'])):
    t=time.time(); k=0; bad=0
    for d,f,w in list(cmds.values())[::1 if 'buster' in n else 6]:
        r=subprocess.run(['taskset','-c','2']+c+I+d+['-c',f,'-o','/tmp/claude-0/s/926963008769/scratchpad/x.o'],cwd=w,capture_output=True); k+=1; bad+=r.returncode!=0
    print('%-15s %4d files, %d refused, %.1f ms a file'%(n,k,bad,1000*(time.time()-t)/k))
