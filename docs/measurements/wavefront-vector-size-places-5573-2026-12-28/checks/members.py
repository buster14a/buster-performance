import subprocess,os,collections,concurrent.futures as cf
S=os.path.dirname(os.path.abspath(__file__)); os.makedirs(S+'/work',exist_ok=True)
A=['__attribute__((unused))','__attribute__((aligned(16)))','__attribute__((packed))','__attribute__((vector_size(16)))','__attribute__((aligned(32), unused))','_Alignas(16)']
forms=['T *@ x;','T *@ *x;','T *const @ x;','T a, @ x;','T a, @ *x, y;','T a, *@ x, y;','T (@ x), y;','T (*@ x), y;','T (*@ x)(int);','T *@ (*x)(int), y;','T *@ x[3];','T a, @ x[2], y;','T b : 3, @ e : 4, x;','T *@ (x), y;','T a, @ (x)[2], y;','T (@ *x)[3];','T a, @ b @ , x;','struct { T a; } @ x;','struct { T a; } *@ x, y;','struct { T a; } y, @ x;','struct { T a; } y, *@ x[2];','T *@ const x;','T *@ volatile @ x;','T @ *@ x @;','T x, y @, z;','T b : 3 @, @ e : 9, x;']
rows=[(a,f,o) for a in A for f in forms for o in ['struct','union','PS']]
def one(r):
    a,f,o=r; i=rows.index(r); m=f.replace('T','int').replace('@',a); kw='struct' if o=='PS' else o; tail=' __attribute__((packed))' if o=='PS' else ''
    src=f'typedef {kw} {{ char c; {m} char d; }}{tail} R;\nint printf(const char*, ...);\nR s;\nint main(void) {{ printf("%d %d %d %d %d\\n", (int)sizeof(R), (int)_Alignof(R), (int)((char*)&s.x - (char*)&s), (int)sizeof s.x, (int)((char*)&s.d - (char*)&s)); return 0; }}\n'
    n=f'{S}/work/o{i}'; open(n+'.c','w').write(src); out=[]
    for name,c in [('clang',['clang','-w']),('gcc',['gcc','-w']),('base',[os.environ['BASECC']]),('cc',[os.environ['BCC']]),('opt',[os.environ['BOPT'],'--wf-opt','-O2'])]:
        p=subprocess.run(c+['-c',n+'.c','-o',n+'.o'],capture_output=True,text=True)
        if p.returncode: out.append(('refused' if p.returncode==1 else f'crash{p.returncode}')+(p.stderr.strip()[-80:] if name=='cc' else '')); continue
        l=subprocess.run(['clang','-no-pie',n+'.o','-o',n+'.x'],capture_output=True)
        out.append(subprocess.run([n+'.x'],capture_output=True,text=True).stdout.strip() if l.returncode==0 else 'link')
    for x in ('.c','.o','.x'):
        if os.path.exists(n+x): os.remove(n+x)
    return out
with cf.ThreadPoolExecutor(6) as ex: res=list(ex.map(one,rows))
c=collections.Counter()
for r,(ref,g,b,cc,opt) in zip(rows,res):
    k=lambda v:'ok' if v==ref or (v.startswith('refused') and ref=='refused') else 'refuses' if v.startswith('refused') else 'WRONG'
    for n,v in (('base',b),('cc',cc),('opt',opt)): c[n,k(v)]+=1
    if k(cc)!='ok' or k(opt)!='ok': print(r[0][15:32],'|',r[1],'|',r[2],'| clang',ref,'| gcc',g,'| base',b,'| cc',cc,'| opt',opt[:20])
print(sorted(c.items()))
