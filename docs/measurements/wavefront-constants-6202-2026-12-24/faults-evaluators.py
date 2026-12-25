import subprocess,os,shutil
from concurrent.futures import ThreadPoolExecutor
R='/home/user/buster'; D='src/buster/compiler/'
P=D+'c_wavefront_pp.c'; L=D+'c_wavefront_lex.c'; W=D+'c_wavefront_lower.c'; O=D+'c_wavefront_c17_cold.c'
M=[(P,'.v = out && tok == WF_TOK_SHL ? 0 : (int64_t)value,','.v = (int64_t)value,'),
(P,'const bool uns = a.uns || (!shift && b.uns);','const bool uns = a.uns || b.uns;'),
(P,'.uns = uns && !compares,','.uns = uns,'),
(P,'r.by_zero = a.by_zero || (!decided && b.by_zero);','r.by_zero = a.by_zero || b.by_zero;'),
(P,'r.by_zero = a.by_zero || (!decided && b.by_zero);','r.by_zero = !decided && b.by_zero;'),
(P,'        r = b;\n        r.by_zero = a.by_zero || b.by_zero;','        r = b;'),
(P,'r.uns = t.uns || f.uns;\n    r.by_zero = c.by_zero || r.by_zero;','r.uns = t.uns || f.uns;'),
(P,'    r.uns = t.uns || f.uns;\n',''),
(P,'ps.i == nf && !r.uns && !r.by_zero;','ps.i == nf && !r.uns;'),
(P,'if (BUSTER_UNLIKELY(vsp > 0u && vs[0].by_zero))','if (false)'),
(L,'const bool middle = (bits & UINT64_C(0x1fffffff)) == UINT64_C(0x10000000);','const bool middle = false;'),
(L,'const bool subnormal = dv != 0.0 && dv < 0x1p-126;','const bool subnormal = false;'),
(W,'wf_const_select(eng, vstack[vsp], vstack[vsp + 1u], top, (op & 1u) != 0u)','wf_const_select(eng, vstack[vsp], top, vstack[vsp + 1u], (op & 1u) != 0u)'),
(W,'top = wf_const_name(missing);','(void)missing;'),
(W,'wf_type_of_word(vec_int_ty != 0u ? vec_int_ty : ty)','wf_type_of_word(ty)'),
(W,'memcpy(&unit, eng->rodata + c->address.offset, 1u << (c->type.word & BUSTER_WF_TY_SIZE_MASK));','memcpy(&unit, eng->rodata + c->address.offset, 1u);'),
(W,'else if (in_string && wf_const_readable(c) && wf_type_is_int(c->type))','else if (in_string && wf_type_is_int(c->type))'),
(W,'r.is_fn = wf_type_is_pointer(r.c.type) && (lv.is_fn || rv.is_fn);','(void)lv;'),
(W,'const uint32_t no_symbol = BUSTER_WF_AC_SYM_DEAD | id;','const uint32_t no_symbol = BUSTER_WF_AC_SYM_DEAD;'),
(W,'skip = reason != WF_REASON_NONE || is_true == (k == WF_TOK_LOR);','skip = false;'),
(W,'    wf_ac_drop_strings_cold(eng, &c, dead ? &nothing : &r);\n','    (void)nothing;\n'),
(O,'                        idx = (int64_t)c.integer;\n','                        idx = 0;\n'),
(O,'wf_const_known(&c) || wf_const_is_missing(&c) || (c.name != 0u && eng->binds[c.name] == 0u)','false'),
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
        q=sh([R+'/build/wf_gates','--fixture','errors',d+'/buster-wf-cc','/usr/local/bin/clang','/tmp/n1/buster-wf-opt']); r.append(f'errors={q.returncode}')
        if False:
            q=sh([R+'/build/wf_gates','--fixture','sema',d+'/buster-wf-cc']); r.append(f'sema={q.returncode}'+('' if q.returncode else ' <-- SURVIVES'))
    shutil.rmtree(d,ignore_errors=True); return i,' '.join(r)
with ThreadPoolExecutor(4) as ex:
    for i,r in ex.map(run,[int(x) for x in __import__("sys").argv[1:]] or range(len(M))): print(i,r,'|',M[i][1][:80].replace('\n',' '),flush=True)
