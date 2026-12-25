import subprocess,os,shutil
from concurrent.futures import ThreadPoolExecutor
R='/home/user/buster'; D='src/buster/compiler/'
P=D+'c_wavefront_pp.c'; L=D+'c_wavefront_lex.c'; W=D+'c_wavefront_lower.c'; O=D+'c_wavefront_c17_cold.c'
M=[
(W,'!(second >= WF_TOK_LOR && second <= WF_TOK_PERCENT)','!(second > WF_TOK_LOR && second <= WF_TOK_PERCENT)'),
(W,'!(second >= WF_TOK_LOR && second <= WF_TOK_PERCENT)','!(second >= WF_TOK_LOR && second < WF_TOK_PERCENT)'),
(W,' && second != WF_TOK_QUESTION && second != WF_TOK_LBRACKET;',' && second != WF_TOK_LBRACKET;'),
(W,' && second != WF_TOK_QUESTION && second != WF_TOK_LBRACKET;',' && second != WF_TOK_QUESTION;'),
(W,'const bool converts = !wf_const_has_type(&c, target) &&','const bool converts = c.kind != WF_CONST_INT &&'),
]
def sh(c,**k): return subprocess.run(c,capture_output=True,text=True,**k)
def run(i):
    f,a,b=M[i]; d=f'/tmp/mt/p{i}'; shutil.rmtree(d,ignore_errors=True); os.makedirs(d+'/buster/compiler')
    s=open(f'{R}/{f}').read()
    if s.count(a)!=1: return i,f'BADPATTERN {s.count(a)}'
    open(d+'/'+f[4:],'w').write(s.replace(a,b)); H=open('/tmp/hostflags').read().split()
    LK=[l for l in open(R+'/tools/wavefront/drivers.flags') if l.startswith('buster-wf-cc link')][0].split()[2:]
    c=sh(['clang','-O0',*H,'-fno-strict-aliasing','-w','-fno-pie','-I'+d,'-Isrc','-Itools/wavefront','-c','tools/wavefront/wf_cc.c','-o',d+'/o'],cwd=R)
    c2=sh(['clang',d+'/o',*LK,'-o',d+'/buster-wf-cc'])
    if c.returncode or c2.returncode: return i,'NOBUILD '+(c.stderr+c2.stderr)[:200]
    r=[]; V=R+'/tests/wavefront/values/'
    def val(n):
        a=sh([d+'/buster-wf-cc','-w','-c',V+n+'.c','-o',d+'/u.o']); 
        if a.returncode: return 1
        sh(['clang','-w','-c',V+n+'_main.c','-o',d+'/m.o']); sh(['clang','-w','-std=gnu17','-c',V+n+'.c','-o',d+'/c.o'])
        sh(['clang','-no-pie',d+'/m.o',d+'/u.o','-o',d+'/x']); sh(['clang','-no-pie',d+'/m.o',d+'/c.o','-o',d+'/y'])
        return 0 if sh([d+'/x']).stdout==sh([d+'/y']).stdout else 1
    for n in ('const_arith','str_subscript','offsetof_index','init_addr','vector_cast','omitted_init'):
        if val(n): r.append(n+'=1'); break
    if not r:
        q=sh([R+'/build/wf_gates','--fixture','errors',d+'/buster-wf-cc','/usr/local/bin/clang','/tmp/h4/buster-wf-opt']); r.append(f'errors={q.returncode}')
        if False:
            q=sh([R+'/build/wf_gates','--fixture','sema',d+'/buster-wf-cc']); r.append(f'sema={q.returncode}'+('' if q.returncode else ' <-- SURVIVES'))
    shutil.rmtree(d,ignore_errors=True); return i,' '.join(r)
with ThreadPoolExecutor(4) as ex:
    for i,r in ex.map(run,[int(x) for x in __import__("sys").argv[1:]] or range(len(M))): print(i,r,'|',M[i][1][:80].replace('\n',' '),flush=True)
