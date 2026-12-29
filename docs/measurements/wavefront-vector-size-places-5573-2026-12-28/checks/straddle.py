import subprocess,sys,os,random,concurrent.futures as cf
CC,OPT=sys.argv[1:3]; D=sys.argv[3]
sys.argv=[sys.argv[0],CC,OPT]
src=open(os.path.dirname(os.path.abspath(__file__))+'/streamvec.py').read(); PRE=src.split("PRE='''")[1].split("'''")[0].replace('\\\\n','\\n')
def prog(fill,form):
    r=random.Random(fill); v=lambda n:'{ '+', '.join(str(r.randrange(-120,120)) for _ in range(n if form!='spec' or n!=fill else 4096))+' }'
    A='__attribute__((vector_size(4096)))'
    t=v(fill)
    d={'after':f'signed char fill[] = {t}, x = 1, c {A} = {v(4096)}, d[] = {v(500)};',
       'before':f'signed char fill[] = {t}, x = 1, {A} c = {v(4096)}, d[] = {v(500)};',
       'spec':f'signed char {A} fill[] = {{ {", ".join(v(4096) for _ in range(fill//4100))} }}, c = {v(4096)}, x = {v(4096)}, d[] = {{ {v(3)} }};',
       'twice':f'signed char fill[] = {t}, c {A} = {v(4096)}, x {A} = {v(4096)}, d[] = {v(500)};',
       'label':f'signed char fill[] = {t}, x = 1, c __asm__("other") {A} = {v(4096)}, d[] = {v(500)};',
       'const':f'static const signed char fill[] = {t}, c {A} __attribute__((aligned(4096))) = {v(4096)}, x {A} = {v(4000)}, d[] = {v(500)};',
       'again':f'extern signed char c {A};\nsigned char fill[] = {t}, c {A} = {v(4096)}, x = 2, d[] = {v(500)};'}[form]
    return PRE+d+'\nint main(void)\n{\n    SHOW(fill);\n    SHOW(x);\n    SHOW(c);\n    SHOW(d);\n    return 0;\n}\n'
def go(k):
    f=f'{D}/{k[1]}_{k[0]}.c'; open(f,'w').write(prog(*k)); res=[]
    for n,cmd in (('clang',['clang','-w','-O0']),('cc',[CC]),('opt',[OPT,'-O2'])):
        o=f+'.'+n; r=subprocess.run(cmd+['-c',f,'-o',o+'.o'],capture_output=True,text=True)
        if r.returncode: res.append((r.returncode,r.stderr[:200])); continue
        subprocess.run(['clang','-no-pie',o+'.o','-o',o],check=True,capture_output=True); q=subprocess.run([o],capture_output=True,text=True); res.append((q.returncode,q.stdout))
    return k,res
K=[(f,m) for f in range(24000,62000,1300) for m in ('after','before','spec','twice','label','const','again')]
bad=0
with cf.ThreadPoolExecutor(8) as ex:
    for k,r in ex.map(go,K):
        if not (r[0]==r[1]==r[2] and r[0][0]==0):
            bad+=1
            if bad<9: print(k,*[str(x)[:200] for x in r],sep='\n   ')
print(len(K),'different',bad)
