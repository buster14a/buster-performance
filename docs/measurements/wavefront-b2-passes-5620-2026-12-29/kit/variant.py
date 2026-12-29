# Throwaway worktrees for comparing prototype edits. The record will hold the diffs.
from pathlib import Path
import sys,shutil,re,subprocess
W=Path('/workspace/scratch')
tag=sys.argv[1]
options=sys.argv[2:]
base=next((x.split('=')[1] for x in options if x.startswith('from=')),'new')
root=W/'arms'/tag
if not root.exists():
    shutil.copytree(W/'arms'/base,root)
S=Path('src/buster/compiler/opt')
T=Path('src/tests/compiler/opt')
def read(p): return (W/'arms'/base/p).read_text()
def save(p,v): (root/p).write_text(v)
def between(v,start,stop,replace=''):
    p=v.index(start)
    return v[:p]+replace+v[v.index(stop,p+len(start)):]
h=read(S/'b2.h')
a=read(S/'b2_soa.c')
t=read(T/'b2.c')
g=read(T/'b2_graphs.c')
if 'extra' in options or 'aux' in options:
    borrowed='aux' in options
    size='16u' if borrowed else '24u'
    h=between(h,'    uint64_t* imm_u64;' if borrowed else '    uint32_t* alias_id;', '};','    const WfOptInstAux* aux;\n')
    h=h.replace('32u * pad',size+' * pad')
    if borrowed:
        h=between(h,'\n    const WfOptInstAux* const aux = sf->base_fn->aux','\n}')
    else:
        h=between(h,'    const __m512i tags0','    _mm512_store_si512(sf->imm_u64')
        h=between(h,'    _mm512_store_si512(sf->alias_id','}')
    h=between(h,'        sf->imm_u64 =' if borrowed else '        sf->alias_id =','        uint32_t i = 0u;', '        sf->aux = fn->aux;\n\n')
    h=between(h,'        memset(sf->imm_u64' if borrowed else '        memset(sf->alias_id','    }\n    return data')
    h=h.replace('The two 16-byte rows become nine columns. Each column spans a multiple of 64 bytes.', 'Keep the auxiliary rows where B1 put them. Only hot columns need padding.')
    for field in ('meta','alias_id'):
        a=re.sub(r'sf->'+field+r'\[(\w+)\]',r'sf->aux[\1].'+field,a)
    if borrowed:
        a=a.replace('const uint64_t* const restrict sf_imm = sf->imm_u64;', 'const WfOptInstAux* const restrict aux = sf->aux;')
        a=a.replace('((sf->op[p1] == WF_IR_OP_ICONST) & wf_b2_fits_i32(sf->imm_u64[p1]) &','((sf->op[p1] == WF_IR_OP_ICONST && wf_b2_fits_i32(sf->imm_u64[p1])) &')
        a=a.replace('const uint64_t imm = ec->sf->imm_u64[v];','const uint64_t imm = v < ec->sf->inst_count ? ec->sf->imm_u64[v] : 0u;')
        a=re.sub(r'(sf->imm_u64|sf_imm)\[((?:\w|->|\[\w+\])+)\]',lambda m: ('aux' if m[1]=='sf_imm' else 'sf->aux')+'['+m[2]+'].imm_u64',a)
        assert not 'sf_imm' in a and not 'sf->imm_u64' in a
        g=g.replace('uint64_t imm[BUSTER_B2G_ROWS];','WfOptInstAux aux[BUSTER_B2G_ROWS];').replace('r->imm[v]','r->aux[v].imm_u64').replace('.imm_u64 = r.imm,','.aux = r.aux,')
    t=t.replace('128u * 32u','128u * '+size).replace('32u * pad',size+' * pad')
    t=t.replace('sf.imm_u64[i], sf.alias_id[i], sf.meta[i]','sf.aux[i].imm_u64, sf.aux[i].alias_id, sf.aux[i].meta' if borrowed else 'sf.imm_u64[i], sf.aux[i].alias_id, sf.aux[i].meta')
    t=t.replace(' && sf.imm_u64[i] == 0u &&\n                 sf.alias_id[i] == 0u && sf.meta[i] == 0u;', ';' if borrowed else ' && sf.imm_u64[i] == 0u;')
    t=t.replace('sf.block_count == 1u &&','sf.block_count == 1u && sf.aux == fn.aux &&')
if 'inplace' in options:
    a=a.replace('const uint64_t* restrict b_gen, const uint64_t* restrict b_kill,','const uint64_t* restrict b_kill,')
    a=a.replace('out, b_gen, b_kill, b_in,','out, b_kill, b_in,')
    a=a.replace('        uint64_t b_gen_stk[64];\n','')
    a=between(a,'        uint64_t* const restrict b_gen =\n','        uint64_t* const restrict b_kill =')
    a=a.replace('depth_ok && b_gen != NULL &&','depth_ok &&').replace('                b_gen[b] = 0u;\n','')
    a=between(a,'        uint64_t* const restrict b_gen = (uint64_t*)','        memset(xbb_id,','''        uint64_t* const restrict b_kill = (uint64_t*)(slab + sz_x1 * 2u);
        uint64_t* const restrict b_in = (uint64_t*)(slab + sz_x1 * 2u + sz_row);
''')
    a=a.replace('memset(b_gen, 0, sz_row * 3u)','memset(b_kill, 0, sz_row * 2u)').replace('sz_x1 * 2u + sz_row * 3u','sz_x1 * 2u + sz_row * 2u')
    a=a.replace('b_gen[','b_in[')
    a=between(a,'    uint64_t* const s_gen =','    uint64_t* const s_kill =')
    a=a.replace('s_gen != NULL && ','').replace('            memset(s_gen, 0, (size_t)nb * 64u);\n','')
    a=a.replace('s_gen[','s_in[')
    a=between(a,'                    const __m512i vgen =','                    const __m512i vkill =')
    a=between(a,'                    const __m512i vnew = _mm512_ternarylogic_epi64(vgen,','                    vdiff =','''                    const __m512i vold = _mm512_load_si512((const void*)(s_in + (size_t)b * 8u));
                    const __m512i vnew = _mm512_ternarylogic_epi64(vold, vout, vkill, 0xF4);
''')
    assert not re.search(r'\b[bs]_gen\b',a)
if 'guard' in options:
    a=a.replace('const bool all = !phis && xacc->up_cnt != 0u', 'const bool all = homes <= 64u && !phis && xacc->up_cnt != 0u')
save(S/'b2.h',h)
save(S/'b2_soa.c',a)
save(T/'b2.c',t)
save(T/'b2_graphs.c',g)
for edit in options:
    if edit.endswith('.diff'):
        subprocess.run(['git','apply',str(W/'study'/edit)],cwd=root,check=True)
