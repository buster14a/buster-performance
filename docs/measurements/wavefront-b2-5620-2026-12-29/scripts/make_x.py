from pathlib import Path
import re, sys

root = Path(sys.argv[1])
h_p = root / "src/buster/compiler/opt/b2.h"
a_p = root / "src/buster/compiler/opt/b2_soa.c"
t_p = root / "src/tests/compiler/opt/b2.c"
g_p = root / "src/tests/compiler/opt/b2_graphs.c"

def between(v, start, stop, replace=''):
    p = v.index(start)
    return v[:p] + replace + v[v.index(stop, p + len(start)):]

h = h_p.read_text()
a = a_p.read_text()
t = t_p.read_text()
g = g_p.read_text()

# 1. b2.h: replace imm_u64/alias_id/meta with const WfOptInstAux* aux;
h = h.replace('    uint64_t* imm_u64;\n    uint32_t* alias_id;\n    uint32_t* meta;\n', '    const WfOptInstAux* aux;\n')
h = h.replace('32u * pad', '16u * pad')
h = between(h, '\n    const WfOptInstAux* const aux = sf->base_fn->aux', '\n}')
h = between(h, '        sf->imm_u64 =', '        uint32_t i = 0u;', '        sf->aux = fn->aux;\n\n')
h = between(h, '        memset(sf->imm_u64', '    }\n    return data')
h = h.replace('The two 16-byte rows become nine columns. Each column spans a multiple of 64 bytes.',
              'Keep the auxiliary rows where B1 put them. Only hot columns need padding.')

# 2. b2_soa.c: route meta, alias_id, imm_u64 through sf->aux
for field in ('meta', 'alias_id'):
    a = re.sub(r'sf->' + field + r'\[(\w+)\]', r'sf->aux[\1].' + field, a)
a = a.replace('const uint64_t* const restrict sf_imm = sf->imm_u64;', 'const WfOptInstAux* const restrict aux = sf->aux;')
a = a.replace('((sf->op[p1] == WF_IR_OP_ICONST) & wf_b2_fits_i32(sf->imm_u64[p1]) &',
              '((sf->op[p1] == WF_IR_OP_ICONST && wf_b2_fits_i32(sf->imm_u64[p1])) &')
a = a.replace('const uint64_t imm = ec->sf->imm_u64[v];',
              'const uint64_t imm = v < ec->sf->inst_count ? ec->sf->imm_u64[v] : 0u;')
a = re.sub(r'(sf->imm_u64|sf_imm)\[((?:\w|->|\[\w+\])+)\]',
           lambda m: ('aux' if m[1] == 'sf_imm' else 'sf->aux') + '[' + m[2] + '].imm_u64', a)
assert 'sf_imm' not in a and 'sf->imm_u64' not in a and 'sf->meta' not in a and 'sf->alias_id' not in a

# 3. b2_graphs.c: update both B2GraphRows and our new B2WideSpec
g = g.replace('uint64_t imm[BUSTER_B2G_ROWS];', 'WfOptInstAux aux[BUSTER_B2G_ROWS];')
g = g.replace('r->imm[v]', 'r->aux[v].imm_u64')
g = g.replace('.imm_u64 = r.imm,', '.aux = r.aux,')
g = g.replace('uint64_t imm[BUSTER_B2GW_ROWS];', 'WfOptInstAux aux[BUSTER_B2GW_ROWS];')
g = g.replace('s->imm[v]', 's->aux[v].imm_u64')
g = g.replace('.imm_u64 = s->imm,', '.aux = s->aux,')

# 4. b2.c: update column round-trip test
t = t.replace('128u * 32u', '128u * 16u').replace('32u * pad', '16u * pad')
t = t.replace('sf.imm_u64[i], sf.alias_id[i], sf.meta[i]', 'sf.aux[i].imm_u64, sf.aux[i].alias_id, sf.aux[i].meta')
t = t.replace(' && sf.imm_u64[i] == 0u &&\n                 sf.alias_id[i] == 0u && sf.meta[i] == 0u;', ';')
t = t.replace('sf.block_count == 1u &&', 'sf.block_count == 1u && sf.aux == fn.aux &&')

h_p.write_text(h)
a_p.write_text(a)
t_p.write_text(t)
g_p.write_text(g)
print("Applied X cleanly!")
