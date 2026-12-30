import subprocess,sys,time
S='/tmp/claude-0/s/848741719886/scratchpad/'
def con(x): return '(sizeof(int) == sizeof(*(8 ? ((void*)((long)(%s) * 0l)) : (int*)8)))'%x
def gen(x): return '_Generic((%s), int: (%s), default: 0)'%(x,'y')
def siz(x): return 'sizeof((char)(%s))'%x
def cho(x): return '__builtin_choose_expr(1, %s, 0)'%x
def ter(x): return '(1 ? %s : 0)'%x
def lit(x): return '(int)sizeof((char[%s ? 3 : 2]){0})'%x
def typ(x): return '({ __typeof__(%s) t = 0; t; })'%x
forms={'is_constexpr':con,'generic':gen,'sizeof':siz,'choose':cho,'cond':ter,'extent':lit,'typeof':typ}
for name,f in forms.items():
    for ev in (0,1):
        row=[]
        for d in (4,8,12,16,20):
            x='x'
            for _ in range(d): x=f(x)
            body='int x, y; int r; int f(void) { int x = 1; %s; return r; }\n'%(('r = %s'%x) if ev else ('r = sizeof(%s)'%x))
            open('/dev/shm/nest.c','w').write(body)
            c=[]
            for drv in sys.argv[1:]:
                t=time.time()
                try: r=subprocess.run([S+drv+'/buster-cc','-w','-c','/dev/shm/nest.c','-o','/dev/shm/nest.o'],capture_output=True,text=True,timeout=10); c.append('%.0f%s'%(1000*(time.time()-t),'' if r.returncode==0 else '!'))
                except subprocess.TimeoutExpired: c.append('>10s')
            row.append('%d: %s'%(d,' / '.join(c)))
        print('%-13s %-9s %s'%(name,'evaluated' if ev else 'sizeof',' | '.join(row)))
