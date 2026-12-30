import subprocess,sys
S='/tmp/claude-0/s/848741719886/scratchpad/'
def nest(a,b,n,x='x'): return a*n+x+b*n
F={'sizeof sizeof':lambda n:'sizeof '*n+'x','sizeof(sizeof(':lambda n:nest('sizeof(',')',n),'parens':lambda n:nest('(',')',n),'subscripts':lambda n:nest('a[',']',n),'calls':lambda n:nest('f(',')',n),'unary':lambda n:'-'*0+'~'*n+'x','casts':lambda n:'(int)'*n+'x','&&':lambda n:'x && '*n+'x','+':lambda n:'x + '*n+'x','?:':lambda n:'x ? x : '*n+'x','=':lambda n:'x = '*n+'x','generic':lambda n:nest('_Generic(1, int: ',')',n),'generic ctl':lambda n:nest('_Generic(',', default: x)',n),'choose':lambda n:nest('__builtin_choose_expr(1, ',', 0)',n),'typeof':lambda n:nest('(__typeof__(','))x',n),'typeof2':lambda n:nest('sizeof(__typeof__(','))',n),'stmt':lambda n:nest('({ ','; })',n),'void*':lambda n:nest('(long)(void*)(',')',n),'members':lambda n:'s'+'->n'*n,',':lambda n:'(x'+', x'*n+')','*&':lambda n:'*&'*n+'x'}
for k,f in F.items():
    row=[]
    for n in (10,30,60,100,250,1000,20000):
        r=[]
        for ev in ('int r = sizeof(%s);','int r = %s;'):
            open('/dev/shm/dp.c','w').write('struct S { struct S *n; } *s; int f(int); int g(int x, int *a) { '+ev%f(n)+' return r; }\n')
            for d in sys.argv[1:]:
                if ev[8]=='%' and d!=sys.argv[1]: continue
                try: p=subprocess.run([S+d+'/buster-cc','-w','-c','/dev/shm/dp.c','-o','/dev/shm/dp.o'],capture_output=True,text=True,timeout=6); r.append('ok' if p.returncode==0 else 'no' if p.returncode==1 else 'CRASH%d'%p.returncode)
                except subprocess.TimeoutExpired: r.append('>6s')
        row.append('%d:%s'%(n,'/'.join(r)))
    print('%-15s %s'%(k,'  '.join(row)))
