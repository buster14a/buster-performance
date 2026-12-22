# mkdump.py TREE OUTDIR on|off: a copy of TREE that prints every name's binding, type extras and waiting parameters at the end of each unit; "off" sends every declaration to wf_lower_tile.
import shutil,sys,os,re
T,O,m=sys.argv[1:4]; shutil.rmtree(O,ignore_errors=True); os.makedirs(O)
for d in 'src','tools': shutil.copytree(T+'/'+d,O+'/'+d)
p=O+'/src/buster/compiler/c_wavefront.c'; s=open(p).read()
i=s.index('static bool wf_compile_memory(WfEngine* eng, bool timed)\n{'); dump='''
#include <stdio.h>
static __attribute__((noinline)) void dmp_unit(WfEngine* eng)
{
    for (uint32_t id = 1u; id <= eng->ident_count; id += 1u)
    {
        const WfBind b = eng->binds[id]; const uint8_t x = eng->ident_ty_extra[id];
        if (b == 0u && x == 0u) continue;
        uint32_t h = 0u, n = 0u; const uint32_t pi = eng->fn_proto_idx[id];
        if (pi != 0u) { const WfLazyProto lp = eng->lazy_protos[pi]; n = lp.tok_len + 1u; h = _mm_crc32_u32(7u, lp.ret_type); for (uint32_t i = 0u; i < lp.tok_len; i += 1u) { const uint8_t k = eng->lazy_tok_k[lp.tok_off + i]; h = _mm_crc32_u8(h, k); if (k >= 1u && k <= 7u) h = _mm_crc32_u32(h, eng->lazy_tok_d[lp.tok_off + i]); } }
        fprintf(stderr, "DMP %.*s bind %016lx ex %02x sym %u wait %u %08x tag %x asm %u\\n", (int)eng->ident_str_len[id], (const char*)wf_ident_ptr(eng, id), (unsigned long)b, x, eng->ident_sym_idx[id], n, h, eng->tag_struct_id[id], eng->ident_asm_off[id] != 0u);
    }
    fprintf(stderr, "DMP unit syms %u structs %u sigs %u arrays %u inl %u failed %d\\n", eng->sym_count, eng->struct_count, eng->fn_sig_count, eng->arr_count, eng->inl_def_count, (int)eng->failed);
}
'''
s=s[:i]+dump+s[i:]
a='static bool wf_compile_memory(WfEngine* eng, bool timed)\n{'; s=s.replace(a,'static bool wf_compile_memory_in(WfEngine* eng, bool timed);\nstatic bool wf_compile_memory(WfEngine* eng, bool timed)\n{\n    const bool r = wf_compile_memory_in(eng, timed);\n    dmp_unit(eng);\n    return r;\n}\nstatic bool wf_compile_memory_in(WfEngine* eng, bool timed)\n{',1)
open(p,'w').write(s)
if m=='off':
    p=O+'/src/buster/compiler/c_wavefront_lower.c'; s=open(p).read(); a='            bool by_phrase = eng->undo_count == 0u && tile != eng->lazy_tile;\n'; assert s.count(a)==1; open(p,'w').write(s.replace(a,'            bool by_phrase = false;\n'))
