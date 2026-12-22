import subprocess, shutil, os, sys, concurrent.futures as cf
S='/tmp/claude-0/s/624688678718/scratchpad'; R='/home/user/buster'
C='src/buster/compiler/c_wavefront_opt_'
V=C+'b1_vec.c'; E=C+'emit.c'; A=C+'b2_soa.c'; K=C+'b1_common.c'; I=C+'interp.c'; B=C+'b2_interp.c'; N=C+'b1_sink.c'
M=[
('mul32 odd lanes',V,'wf_b1_vec_shuffle(fc, 0xF5u, a), wf_b1_vec_shuffle(fc, 0xF5u, b));','wf_b1_vec_shuffle(fc, 0xFAu, a), wf_b1_vec_shuffle(fc, 0xFAu, b));'),
('mul32 order',V,'WF_VEC_PUNPCKLDQ, wf_b1_vec_shuffle(fc, 0x08u, even), wf_b1_vec_shuffle(fc, 0x08u, odd)','WF_VEC_PUNPCKLDQ, wf_b1_vec_shuffle(fc, 0x08u, odd), wf_b1_vec_shuffle(fc, 0x08u, even)'),
('mul64 cross shift',V,'wf_b1_vec2(fc, WF_VEC_PADDQ, x, y), wf_b1_vec_const(fc, 32u, 0u));','wf_b1_vec2(fc, WF_VEC_PADDQ, x, y), wf_b1_vec_const(fc, 31u, 0u));'),
('mul64 one cross',V,'wf_b1_vec2(fc, WF_VEC_PADDQ, x, y), wf','wf_b1_vec2(fc, WF_VEC_PADDQ, x, ((void)y, x)), wf'),
('mul8 mask',V,'wf_b1_vec_const_lanes(fc, 0xFFu, 2u)','wf_b1_vec_const_lanes(fc, 0x7Fu, 2u)'),
('unsigned as signed',V,'    if (t->is_unsigned)\n    {\n        // Without','    if (false)\n    {\n        // Without'),
('sign of a wrong width',V,'UINT64_C(1) << (8u * t->lane - 1u), t->lane);\n        x =','UINT64_C(1) << (8u * t->lane - 1u), 8u);\n        x ='),
('gt64 borrow swapped',V,'WF_VEC_PSUBQ, y, x);','WF_VEC_PSUBQ, x, y);'),
('gt64 lane',V,'        r = wf_b1_vec_shuffle(fc, 0xF5u, r);','        r = wf_b1_vec_shuffle(fc, 0xA0u, r);'),
('gt64 same ignored',V,'wf_b1_vec2(fc, WF_VEC_PAND, borrow, same)','((void)same, borrow)'),
('eq64 one half',V,'r = t->lane == 8u ? wf_b1_vec2(fc, WF_VEC_PAND, r, wf_b1_vec_shuffle(fc, 0xB1u, r)) : r; // both halves',''),
('mask not inverted',V,'r = tok == WF_TOK_GE || tok == WF_TOK_LE ? wf_b1_vec_not(fc, r) : r;',''),
('mask inverted',V,'r = tok == WF_TOK_NE ? wf_b1_vec_not(fc, r) : r;','r = tok == WF_TOK_EQ ? wf_b1_vec_not(fc, r) : r;'),
('compare operands',V,'greater ? a : b, greater ? b : a);','greater ? b : a, greater ? a : b);'),
('fp greater operands',V,'pred, swap ? b : a, swap ? a : b);','pred, a, b);(void)swap;'),
('fp != ordered',V,'tok == WF_TOK_NE ? 4u','tok == WF_TOK_NE ? 7u'),
('compare width',V,'(uint32_t)WF_VEC_PCMPEQD : WF_VEC_PCMPEQB + wf_b1_vec_log2(t), a, b);','(uint32_t)WF_VEC_PCMPEQD : WF_VEC_PCMPEQB + (wf_b1_vec_log2(t) == 1u ? 2u : wf_b1_vec_log2(t)), a, b);'),
('byte shift keep',V,'wf_b1_vec2(fc, WF_VEC_PADDB, wf_b1_vec2(fc, WF_VEC_PADDB, s.sign, s.sign), wf','wf_b1_vec2(fc, WF_VEC_PADDB, s.sign, wf'),
('byte sign lost',V,'        if (!t->is_unsigned)\n        {\n            // Extends','        if (!t->is_unsigned && t->lane != 1u)\n        {\n            // Extends'),
('sar64 logical',V,'        if (!t->is_unsigned)\n        {\n            // Extends','        if (!t->is_unsigned && t->lane != 8u)\n        {\n            // Extends'),
('sar as shr',V,'WF_VEC_PSRAW + k, a, s->count);','WF_VEC_PSRLW + k, a, s->count);'),
('lane by lane: high half',V,'h != 0u ? wf_b1_vec_shuffle(fc, 0xEEu, b) : b);','b);'),
('lane by lane: place',V,'r = k != 0u ? wf_b1_emit_op2(fc, WF_IR_OP_SHL, WF_IR_TY_I64, r, at) : r;','r = k != 0u ? wf_b1_emit_op2(fc, WF_IR_OP_SHL, WF_IR_TY_I64, r, wf_b1_emit_iconst(fc, WF_IR_TY_I64, bits * (per_half - k))) : r;'),
('lane by lane: sign',V,'const uint8_t widen = t->is_unsigned ? WF_IR_OP_ZEXT : WF_IR_OP_SEXT;','const uint8_t widen = WF_IR_OP_ZEXT;'),
('lane by lane: division',V,'t->is_unsigned ? WF_IR_OP_UREM : WF_IR_OP_SREM','WF_IR_OP_UREM'),
('splat of 64 bits',V,'t->lane == 8u ? 0x44u : 0u, v);','0u, v);'),
('negation swapped',V,'n, wf_b1_vec_const(fc, 0u, 0u), x);','n, x, wf_b1_vec_const(fc, 0u, 0u));'),
('fp negation width',V,'x, wf_b1_vec_const_lanes(fc, UINT64_C(1) << (8u * t.lane - 1u), t.lane))','x, wf_b1_vec_const_lanes(fc, UINT64_C(1) << (8u * t.lane - 1u), 8u))'),
('subscript lane',V,'const uint32_t shift = 8u * (at % 4u);','const uint32_t shift = 8u * ((at % 4u) ^ t->lane) % 32u;'),
('subscript word',V,'t->lane == 8u ? 0xEEu : word, v);','t->lane == 8u ? 0xEEu : word ^ 1u, v);'),
('list halves',V,'wf_b1_vec2(fc, WF_VEC_PUNPCKLQDQ, half[0], half[1]);\n    }\n    return r;','wf_b1_vec2(fc, WF_VEC_PUNPCKLQDQ, half[1], half[0]);\n    }\n    return r;'),
('list constants',V,'v = fixed != 0u ? wf_b1','v = false ? wf_b1'),
('list high half',V,'r = n != 16u || wf_b1_vec_is_zero(fc->ssa, half[1]) ? half[0]','r = n != 16u || !wf_b1_vec_is_zero(fc->ssa, half[1]) ? half[0]'),
('list float order',V,'wf_b1_vec1(fc, WF_VEC_FROM_FP, 0u, WF_IR_TY_V128, x),\n                                 wf_b1_vec1(fc, WF_VEC_FROM_FP, 0u, WF_IR_TY_V128, y));','wf_b1_vec1(fc, WF_VEC_FROM_FP, 0u, WF_IR_TY_V128, y),\n                                 wf_b1_vec1(fc, WF_VEC_FROM_FP, 0u, WF_IR_TY_V128, x));'),
('second piece',V,'wf_b1_vec_piece(fc, &b, off, n));','wf_b1_vec_piece(fc, &b, 0u, n));'),
('written variable not found',V,'found = fc->vec_written[k] == ident_id;','found = false;'),
('small vector store',V,'n == 2u ? WF_IR_TY_I16 : WF_IR_TY_I8, x)','WF_IR_TY_I8, x)'),
('emit pand',E,'[WF_VEC_PAND] = { 0x66u, 0xDBu }','[WF_VEC_PAND] = { 0x66u, 0xDFu }'),
('emit paddw saturates',E,'[WF_VEC_PADDW] = { 0x66u, 0xFDu }','[WF_VEC_PADDW] = { 0x66u, 0xDDu }'),
('emit punpck high',E,'[WF_VEC_PUNPCKLDQ] = { 0x66u, 0x62u }','[WF_VEC_PUNPCKLDQ] = { 0x66u, 0x6Au }'),
('emit subps width',E,'[WF_VEC_SUBPS] = { 0u, 0x5Cu }','[WF_VEC_SUBPS] = { 0x66u, 0x5Cu }'),
('emit movq narrow',E,'m.dst_reg, m.src0_reg, m.cc_scale == 8u, -1);','m.dst_reg, m.src0_reg, false, -1);'),
('emit rex',E,'(((uint32_t)reg >> 1) & 4u) | (((uint32_t)rm >> 3) & 1u)','(((uint32_t)rm >> 1) & 4u) | (((uint32_t)reg >> 3) & 1u)'),
('emit constant argument',E,'            if (xmm && a.width == 16u)','            if (xmm && a.width == 17u)'),
('emit parameter class',E,'                            : ty == WF_IR_TY_V128            ? (uint8_t)WF_IR_ABI_VEC16\n',''),
('match argument class',A,'                            : ty == WF_IR_TY_V128      ? (uint8_t)WF_IR_ABI_VEC16\n',''),
('match argument path',A,' | _mm512_cmpeq_epi8_mask(ty, v_v128);',';(void)v_v128;'),
('match two-address',A,'fl |= op == WF_IR_OP_VEC_BIN ? BUSTER_WF_VMOP_F_TWO_ADDR : 0u;',''),
('list lanes of a member',N,'const bool same = vectors || (','const bool same = (vectors && false) || ('),
('choice of vectors',N,'wf_b1_wfty_is_agg_val(eng, tw) || wf_ty_is_vector(eng, tw) ? tw','wf_b1_wfty_is_agg_val(eng, tw) ? tw'),
# the interpreters': wf_opt_test and wf_opt_b2_test --exec
('interp swapped',I,'r = _mm_sub_epi16(a, b)','r = _mm_sub_epi16(b, a)'),
('interp unsigned',I,'r = _mm_cmpgt_epi16(a, b)','r = _mm_cmpgt_epi16(_mm_xor_si128(a, _mm_set1_epi16(-32768)), _mm_xor_si128(b, _mm_set1_epi16(-32768)))'),
('interp width',I,'r = _mm_add_epi32(a, b)','r = _mm_add_epi16(a, b)'),
('interp mask',I,'(imm & 4u) != 0u ? ones : _mm_setzero_si128());\n            break;\n        }\n        case WF_VEC_CMPPD','(imm & 4u) == 0u ? ones : _mm_setzero_si128());\n            break;\n        }\n        case WF_VEC_CMPPD'),
('interp undefined lane',I,'lane == 2u ? _mm_cmpeq_epi16(s, zero)','lane == 2u ? _mm_cmpeq_epi8(s, zero)'),
('interp undefined count',I,'s = counted ? _mm_sll_epi32(sa, b) : ones;','s = _mm_sll_epi32(sa, b);'),
('interp float above',I,'s = what == WF_VEC_FROM_FP ? _mm_or_si128(s, _mm_andnot_si128(low, ones)) : s;',''),
('b2 interp operand width',B,'const uint32_t from = two ? 16u : pm->cc_scale;','const uint32_t from = two ? 16u : 4u;'),
('b2 interp operands',B,'const WfB2iVal b = two ? wf_b2i_reg(m, pm->src1_reg, 16u)','const WfB2iVal b = two ? wf_b2i_reg(m, pm->src0_reg, 16u)'),
('b2 interp constant argument',B,'x = pm->width == 16u ? wf_b2i_pooled(wf_b2i_fn(m), pm) : wf_b2i_const(wf_b2i_both(pm));','x = wf_b2i_const(wf_b2i_both(pm));'),
]
only=sys.argv[1:]
Z='-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -fno-strict-aliasing'
def sh(c,t=240,**k):
    try: return subprocess.run(c,shell=True,capture_output=True,text=True,timeout=t,errors='replace',**k)
    except subprocess.TimeoutExpired: return subprocess.CompletedProcess(c,124,'','timeout')
T='/tests/wavefront/'
FX=['vector_arith','vector_mul','vector_div','vector_divmod']
os.makedirs(S+'/m4',exist_ok=True)
for f in FX: sh(f'cd {R}{T}values && clang -std=gnu17 -w -c {f}_main.c -o {S}/m4/{f}.m.o && clang -std=gnu17 -w -c {f}.c -o {S}/m4/{f}.c.o && clang {S}/m4/{f}.c.o {S}/m4/{f}.m.o -lm -o {S}/m4/{f}.ref && {S}/m4/{f}.ref > {S}/m4/{f}.txt')
sh(f'clang -w -O0 {R}{T}opt_exec/vectors.c -o {S}/m4/v.ref && {S}/m4/v.ref > {S}/m4/v.txt')
def run(i):
    name,f,a,b=M[i]
    if only and name not in only: return None
    d=f'{S}/m4/{i}'; shutil.rmtree(d,ignore_errors=True); os.makedirs(d+'/tools')
    shutil.copytree(R+'/src',d+'/src'); shutil.copytree(R+'/tools/wavefront',d+'/tools/wavefront')
    t=open(d+'/'+f).read(); n=t.count(a)
    if n!=1: return (name,f'PATTERN {n}')
    open(d+'/'+f,'w').write(t.replace(a,b)); by=[]
    if f in (I,B):
        r=sh(f'cd {d} && clang -std=gnu17 -O1 {Z} -w -Isrc -Itools/wavefront tools/wavefront/wf_opt_test.c -o t1 -lm & cd {d} && clang -std=gnu17 -O1 {Z} -w -Isrc -Itools/wavefront tools/wavefront/wf_opt_b2_test.c -o t2 -lm; wait')
        if not (os.path.exists(d+'/t1') and os.path.exists(d+'/t2')): return (name,'BUILD '+r.stderr[:200])
        by+= ['wf_opt_test'] if sh(f'{d}/t1 --ir',cwd=d).returncode else []
        by+= ['--exec'] if sh(f'{d}/t2 --exec',cwd=d).returncode else []
    else:
        r=sh(f'cd {d} && clang -O1 {Z} -w -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_opt_cc.c -o opt')
        if r.returncode: return (name,'BUILD '+r.stderr[:300])
        for g in ['v']+FX:
            src=f'{R}{T}opt_exec/vectors.c' if g=='v' else f'{R}{T}values/{g}.c'
            r=sh(f'{d}/opt -std=gnu17 -w -O2 --opt-strict {"--opt-verify" if g=="v" else ""} -c {src} -o {d}/{g}.o',60)
            if r.returncode: by.append(('vectors' if g=='v' else g)+(' refused' if 'checker' not in r.stderr and 'verif' not in r.stderr else ' checker')); continue
            r=sh(f'clang {d}/{g}.o {"" if g=="v" else S+"/m4/"+g+".m.o"} -lm -o {d}/{g}.x && {d}/{g}.x > {d}/{g}.txt',30)
            if r.returncode or open(f'{d}/{g}.txt').read()!=open(f'{S}/m4/{g}.txt').read(): by.append('vectors' if g=='v' else g)
    shutil.rmtree(d,ignore_errors=True)
    return (name,', '.join(by) or 'NOT CAUGHT')
with cf.ThreadPoolExecutor(4) as x:
    res=[r for r in x.map(run,range(len(M))) if r]
for n,r in res: print(f'{n:32} {r}')
print(sum(1 for _,r in res if 'NOT' in r or 'PATTERN' in r or 'BUILD' in r),'of',len(res),'not caught')
