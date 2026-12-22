exec(open('/tmp/claude-0/s/624688678718/scratchpad/v/mut.py').read().split("def run(i):")[0].replace("only=sys.argv[1:]","only=sys.argv[1:]"))
M=[
('run past a vector',V,' && (uint32_t)first / total == ((uint32_t)first + count - 1u) / total;',';'),
('run of the other vector',V,'run && (uint32_t)first >= total ? &src[1] : &src[0];','run && (uint32_t)first >= total ? &src[0] : &src[1];'),
('run from its start',V,'run ? ((uint32_t)first % total) * t->lane : 0u;','0u;'),
('unpack operands',V,'.a = (uint8_t)pair[0], .b = (uint8_t)pair[1] } : r;','.a = (uint8_t)pair[1], .b = (uint8_t)pair[0] } : r;'),
('unpack half',V,'16u * pair[lane & 1u] + half + (lane / 2u)','16u * pair[lane & 1u] + (half ^ 8u) + (lane / 2u)'),
('unpack any lane',V,'same = same && (from[k] < 0 ||','same = (same || k > 13u) && (from[k] < 0 ||'),
('pshufd lane',V,'(uint32_t)lanes[w] % 4u : w) << (2u * w);','(uint32_t)lanes[w] % 4u : w) << (2u * (w ^ 1u));'),
('shufps operands',V,'.a = (uint8_t)half[0], .b = (uint8_t)half[1] };','.a = (uint8_t)half[1], .b = (uint8_t)half[0] };'),
('shufps from three',V,'fits = fits && (lanes[w ^ 1u] < 0 || other == block);','(void)other;'),
('lanes that straddle',V,'whole = whole && (uint32_t)from[k] % 4u == k % 4u && (lanes','whole = whole && (lanes'),
('lanes of two',V,' && (lanes[k / 4u] < 0 || lanes[k / 4u] == lane);',';'),
('third block',V,'two = two && (block[slot] == from_block || block[slot] == UINT32_MAX);',''),
('block of a vector',V,'(of % blocks) * block_bytes, block_bytes);','0u, block_bytes);'),
('lane of the other',V,'wf_b1_vec_src_lane(fc, t, &src[of / total], of % total)','wf_b1_vec_src_lane(fc, t, &src[0], of % total)'),
('lane place',V,'(int64_t)k * t->lane), 0u, wf_ir_meta_pack(1u, 0u));\n    }\n    return r;','(int64_t)(k ^ 1u) * t->lane), 0u, wf_ir_meta_pack(1u, 0u));\n    }\n    return r;'),
('high mask',V,'high, wf_b1_emit_iconst(fc, WF_IR_TY_I32, 16u)));','high, wf_b1_emit_iconst(fc, WF_IR_TY_I32, 15u)));'),
('test of one half',V,'wf_b1_vec2(fc, WF_VEC_POR, set[0], set[1])','((void)set[1], set[0])'),
('test of either',V,'set[k] = wf_b1_vec2(fc, WF_VEC_PAND, v,','set[k] = wf_b1_vec2(fc, WF_VEC_POR, v,'),
('insert half',V,'const uint32_t at = (imm & 1u) * 16u;','const uint32_t at = (~imm & 1u) * 16u;'),
('rounds order',V,'k == 0u ? a : wf_b1_materialize_rval(fc, args[k]));','k == 0u ? a : wf_b1_materialize_rval(fc, args[3u - k]));'),
('predicate',V,'WF_X86_VPCMPUB, imm & 7u)','WF_X86_VPCMPUB, imm & 3u)'),
('mask ignored',V,'bits == UINT64_MAX ? r :','bits != 1u ? r :'),
('mask ignored 2',V,'wf_b1_const_int(fc->ssa, mask, &bits) && bits == UINT64_MAX ? r :','true ? r :'),
('permute order',V,'{ { 1u, 0u, 2u },','{ { 0u, 1u, 2u },'),
('table halves',V,'{ { 1u, 0u, 2u },','{ { 1u, 2u, 0u },'),
('blend order',V,'{ 0u, 1u, 2u }, { 2u, 0u, 1u } };','{ 0u, 2u, 1u }, { 2u, 0u, 1u } };'),
('shift by a word',V,'wf_b1_word(fc, args[1], false));\n                res','wf_b1_word(fc, args[1], true));\n                res'),
('shift direction',N,'{ "ia32_psllqi128", WF_B1_VB_SHIFT, 2u, 0u, WF_VEC_PSLLQ },','{ "ia32_psllqi128", WF_B1_VB_SHIFT, 2u, 0u, WF_VEC_PSRLQ },'),
('immediate of another',N,'{ "ia32_palignr128", WF_B1_VB_TWO, 3u, 2u, WF_VEC_PALIGNR },','{ "ia32_palignr128", WF_B1_VB_TWO, 3u, 0u, WF_VEC_PALIGNR },'),
('punpckhbw code',E,'[WF_VEC_PUNPCKHBW] = { 0x66u, 0x68u }','[WF_VEC_PUNPCKHBW] = { 0x66u, 0x60u }'),
('punpckhwd code',E,'[WF_VEC_PUNPCKHWD] = { 0x66u, 0x69u }','[WF_VEC_PUNPCKHWD] = { 0x66u, 0x6Au }'),
('punpcklwd code',E,'[WF_VEC_PUNPCKLWD] = { 0x66u, 0x61u }','[WF_VEC_PUNPCKLWD] = { 0x66u, 0x62u }'),
('punpckhqdq code',E,'[WF_VEC_PUNPCKHQDQ] = { 0x66u, 0x6Du }','[WF_VEC_PUNPCKHQDQ] = { 0x66u, 0x6Cu }'),
('shufps prefix',E,'[WF_VEC_SHUFPS] = { 0u, 0xC6u }','[WF_VEC_SHUFPS] = { 0x66u, 0xC6u }'),
('sha1 messages',E,'[WF_VEC_SHA1MSG1] = { 0u, 0xC9u, 0x38u }, [WF_VEC_SHA1MSG2] = { 0u, 0xCAu, 0x38u }','[WF_VEC_SHA1MSG1] = { 0u, 0xCAu, 0x38u }, [WF_VEC_SHA1MSG2] = { 0u, 0xC9u, 0x38u }'),
('sha256 messages',E,'[WF_VEC_SHA256MSG1] = { 0u, 0xCCu, 0x38u }, [WF_VEC_SHA256MSG2] = { 0u, 0xCDu, 0x38u }','[WF_VEC_SHA256MSG1] = { 0u, 0xCDu, 0x38u }, [WF_VEC_SHA256MSG2] = { 0u, 0xCCu, 0x38u }'),
('pmovmskb operands',E,'code[what][1], m.dst_reg, m.src0_reg, false, imm);','code[what][1], what == WF_VEC_PMOVMSKB ? m.src0_reg : m.dst_reg, what == WF_VEC_PMOVMSKB ? m.dst_reg : m.src0_reg, false, imm);'),
('immediate dropped',E,'((uint64_t)imm << 48), 7u)','((uint64_t)(imm & 1u) << 48), 7u)'),
('wide part',E,'| ((uint64_t)part << 48) | ((uint64_t)part << 56), 8u);','| ((uint64_t)part << 48) | ((uint64_t)(part ^ 1u) << 56), 8u);'),
('wide address',E,'((modrm | 0x40u) << 40) | ((uint64_t)part << 48)','((modrm | 0x40u) << 40) | ((uint64_t)(part & 1u) << 48)'),
('wide register',E,'0x7Du - 8u * k;','0x7Du;'),
('wide compare operands',E,'0xC93E407DB362','0xC83E4075B362'),
('blend without a mask',E,'0x016F497FE162','0x016F487FE162'),
('result at the operand',E,'wf_ke_load(e, 8u, rax, at, 24);','wf_ke_load(e, 8u, rax, at, 16);'),
('rounds constant',E,'wf_ke_load(e, 16u, xmm0, at, 32);','wf_ke_load(e, 16u, xmm0, at, 16);'),
('i majority',I,'return (x & y) | (x & z) | (y & z);','return (x & y) | (x & z);'),
('i choose',I,'return (x & y) | (~x & z);','return (x & z) | (~x & y);'),
('i rounds state',I,'uint32_t s[8] = { b[3], b[2], a[3], a[2],','uint32_t s[8] = { b[3], b[2], a[2], a[3],'),
('i sha1 msg2',I,'r[0] = wf_interp_rol(a[0] ^ r[3], 1u);','r[0] = wf_interp_rol(a[0] ^ b[3], 1u);'),
('i sha256 msg2',I,'r[2] = a[2] + wf_interp_sigma(r[0],','r[2] = a[2] + wf_interp_sigma(b[0],'),
('i round words',I,'b[3u - i] + s[4] + k[imm & 3u];','b[i] + s[4] + k[imm & 3u];'),
('i pick',I,'r = _mm_unpackhi_epi8(a, b); break;','r = _mm_unpackhi_epi8(b, a); break;'),
('i shufps',I,'(int)(4u + ((imm >> 4) & 3u))','(int)(((imm >> 4) & 3u))'),
('i align',I,'(imm < 32u ? imm : 32u)','(imm < 31u ? imm : 31u)'),
('i index undefined',I,'_mm_set1_epi8((char)0x8F)','_mm_set1_epi8((char)0x0F)'),
('i index unread bits',I,'_mm_set1_epi8((char)0x8F)','_mm_set1_epi8((char)0xFF)'),
('i mask undefined',I,'s = _mm_cvtsi32_si128(_mm_movemask_epi8(sa));','s = _mm_setzero_si128();'),
('i sha undefined',I,'!= 0 ? _mm_setzero_si128() : ones;\n                break;\n            }','!= 0 ? _mm_setzero_si128() : sa;\n                break;\n            }'),
('i compares',I,'kind == 1u ? x < y :','kind == 1u ? (int8_t)x < (int8_t)y :'),
('i compares undefined',I,'r[1] |= (uint64_t)((sh[0][i] | sh[1][i]) != 0u) << i;',''),
('i masked bytes read',I,'k == 1u ? words[0] | undef[0] : UINT64_MAX;','k == 9u ? words[0] | undef[0] : UINT64_MAX;'),
('i table index',I,'1u + ((v[0][i] >> 6) & 1u)','2u - ((v[0][i] >> 6) & 1u)'),
('i blend',I,'((words[0] >> i) & 1u) != 0u ? 1u : 2u;','((words[0] >> i) & 1u) != 0u ? 2u : 1u;'),
('i undefined table index',I,'table ? (sh[0][i] & 127u) != 0u : ((undef[0] >> i) & 1u) != 0u;','table ? false : ((undef[0] >> i) & 1u) != 0u;'),
('i undefined mask',I,'table ? (sh[0][i] & 127u) != 0u : ((undef[0] >> i) & 1u) != 0u;','table ? (sh[0][i] & 127u) != 0u : false;'),
('i rounds undefined',I,'wf_interp_bytes_defined(undef, 40u) ? 0 : 0xFF','wf_interp_bytes_defined(undef, 0u) ? 0 : 0xFF'),
]
os.makedirs(S+'/m6',exist_ok=True)
F=f'{R}{T}opt_exec/builtins.c'
sh(f'clang -O0 -w {F} -o {S}/m6/ref && {S}/m6/ref > {S}/m6/ref.txt')
def run(i):
    name,f,a,b=M[i]
    if only and name not in only: return None
    d=f'{S}/m6/{i}'; shutil.rmtree(d,ignore_errors=True); os.makedirs(d+'/tools')
    shutil.copytree(R+'/src',d+'/src'); shutil.copytree(R+'/tools/wavefront',d+'/tools/wavefront')
    t=open(d+'/'+f).read(); n=t.count(a)
    if n!=1: return (name,f'PATTERN {n}')
    open(d+'/'+f,'w').write(t.replace(a,b)); by=[]
    if f in (I,B):
        sh(f'cd {d} && clang -std=gnu17 -O1 {Z} -w -Isrc -Itools/wavefront tools/wavefront/wf_opt_test.c -o t1 -lm')
        if not os.path.exists(d+'/t1'): return (name,'BUILD')
        r=sh(f'{d}/t1 --ir',cwd=d); by+= ['wf_opt_test'] if r.returncode else []
    else:
        r=sh(f'cd {d} && clang -O1 {Z} -w -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_opt_cc.c -o opt')
        if r.returncode: return (name,'BUILD '+r.stderr[:300])
        r=sh(f'{d}/opt -w -O2 --opt-strict --opt-verify -c {F} -o {d}/b.o',60)
        if r.returncode: by.append('refused')
        else:
            r=sh(f'clang {d}/b.o -o {d}/b.x && {d}/b.x > {d}/b.txt',30)
            if r.returncode or open(d+'/b.txt').read()!=open(S+'/m6/ref.txt').read(): by.append('builtins')
    shutil.rmtree(d,ignore_errors=True)
    return (name,', '.join(by) or 'NOT CAUGHT')
with cf.ThreadPoolExecutor(3) as x:
    res=[]
    for r in x.map(run,range(len(M))):
        if r:
            res.append(r)
            if r[1] not in('builtins','wf_opt_test','refused'): print(f'{r[0]:28} {r[1]}',flush=True)
print(sum(1 for _,r in res if 'NOT' in r or 'PATTERN' in r or 'BUILD' in r),'of',len(res),'not caught')
