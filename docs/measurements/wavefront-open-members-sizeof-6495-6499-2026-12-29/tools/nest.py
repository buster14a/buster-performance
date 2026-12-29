import sys,subprocess,time
S='/tmp/claude-0/s/459211951832/scratchpad'
for form in ('sizeof({x})','sizeof(1 + {x} * 2)','sizeof(-({x}))','sizeof(char[{x}])','_Alignof(__typeof__(1 + {x}))','sizeof(y ? {x} : 1)','sizeof((char){x})','sizeof(&*({x} + "a"))', 'sizeof(p[{x}])'):
    out=[]
    for n in (4,8,12,16,20,40,100):
        x='y'
        for _ in range(n): x=form.replace('{x}',x)
        open('c.c','w').write('int y; char* p; int f(void) { return (int)sizeof(1 + '+x+'); }\n')
        t=time.time()
        try: r=subprocess.run([S+'/'+sys.argv[1],'-w','-c','c.c','-o','/dev/null'],capture_output=True,text=True,timeout=6); out.append(f'{n}:{time.time()-t:.3f}/{r.returncode}'+(r.stderr.strip()[-60:] if r.returncode else ''))
        except subprocess.TimeoutExpired: out.append(f'{n}:>6'); break
    print(form,*out)
