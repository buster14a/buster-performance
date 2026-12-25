#!/usr/bin/env python3
# plant.py TREE OUT [NAME...]: a build of TREE's drivers for each planted fault, without optimization, in OUT/NAME/{wf-cc,wf-opt}; prints NAME=COMMAND for semacells.py
import subprocess,sys,os,shutil,multiprocessing as mp
L='src/buster/compiler/c_wavefront_lower.c'; C='src/buster/compiler/c_wavefront_c17_cold.c'; O='src/buster/compiler/c_wavefront_opt_ops.c'; B='src/buster/compiler/c_wavefront_opt_b1_common.c'
PLAIN='''    const uint32_t wide = (l & 3u) > (r & 3u) ? l : (l & 3u) < (r & 3u) ? r : l | r;
    return shifts ? l : wide;'''
INTS='''            const uint32_t s = sa > sb ? sa : sb;
            const uint32_t promo = s < 2u ? 2u : s;
            const bool uns = (promo == sa && (a & BUSTER_WF_TY_UNSIGNED) != 0u) ||
                             (promo == sb && (b & BUSTER_WF_TY_UNSIGNED) != 0u);'''
SHIFT='''            const uint32_t common = wf_ty_common_int(lty, rty);
            const uint32_t csz'''
FPC='''    const uint32_t cty = wf_ty_common(lty, rty);
    const bool is_f64 = wf_ty_is_f64(cty);
    const uint8_t r_tmp = (dst_reg == WF_REG_R11) ? WF_REG_RCX : WF_REG_R11;
    if ((rhs & (BUSTER_WF_VAL_IMM'''
FPR='''        wf_emit_fp_arith_cold(eng, kind, is_f64, dst_reg, dst_reg, r_tmp);
        result = wf_val_pack(dst_reg, 0u, cty, 0);
    }
    return result;
}

// A __int128 object'''
OPC='''    else
    {
        out = wf_op_binary(fc, tok, kind, l, r);
    }
    return out;'''
SC='''            uint32_t r = right_first ? wf_b1_materialize_as(fc, rhs, a.in) : BUSTER_WF_IR_VAL_NONE;'''
SE='''            res = wf_op_compares(tok) ? wf_b1_make_cmp_i1(id) : wf_b1_make_rval(id, a.out, 0u);
        }
        else if (a.how == WF_ARITH_STEP)'''
W='        const WfArith a = wf_arith(fc->eng, tok, lty, rty);\n'
F32='BUSTER_WF_TY_FLOAT | 2u'; 
M={
 'low-bit-cc': (C,[('add128[] = { 0x48u, 0x01u, 0xC8u, 0x4Cu, 0x11u, 0xDAu };','add128[] = { 0x48u, 0x01u, 0xC8u, 0x4Cu, 0x11u, 0xDAu, 0x48u, 0x83u, 0xC8u, 0x01u };')]),
 'low-bit-opt': (O,[(OPC,OPC.replace('l, r);\n','l, r);\n        out = kind.ir_ty == WF_IR_TY_I128 && tok == WF_TOK_PLUS ? wf_b1_emit_op2(fc, WF_IR_OP_OR, WF_IR_TY_I128, out, wf_b1_emit_iconst(fc, WF_IR_TY_I128, 1u)) : out;\n'))]),
 'sign-cc': (L,[(INTS,INTS.replace(') ||\n',') &&\n'))]),
 'sign-opt': (L,[(PLAIN,PLAIN.replace('l | r;','l & r;'))]),
 'width-cc': (L,[(INTS,INTS.replace('sa > sb ? sa : sb','sa'))]),
 'width-opt': (L,[(PLAIN,PLAIN.replace('(l & 3u) > (r & 3u) ? l : (l & 3u) < (r & 3u) ? r : l | r','l'))]),
 'shift-type-cc': (L,[('                                    const uint32_t sh_sz = wf_ty_size_log2(lty) < 2u ? 2u : wf_ty_size_log2(lty);\n                                    const bool sh_uns = (lty & BUSTER_WF_TY_UNSIGNED) != 0u;','                                    lty = common;\n                                    const uint32_t sh_sz = wf_ty_size_log2(lty) < 2u ? 2u : wf_ty_size_log2(lty);\n                                    const bool sh_uns = (lty & BUSTER_WF_TY_UNSIGNED) != 0u;'),
                       ('result = wf_emit_binop_rare_tail_cold(eng, kind, lty, common, rsz, is_uns, dst_reg, src_reg);','result = wf_emit_binop_rare_tail_cold(eng, kind, common, common, rsz, is_uns, dst_reg, src_reg);')]),
 'shift-type-opt': (L,[(PLAIN,PLAIN.replace('shifts ? l : wide','shifts ? ((rty & 3u) < 2u ? 2u : rty) : wide'))]),
 'double-in-float-cc': (L,[(FPC,FPC.replace('    const uint32_t cty = wf_ty_common(lty, rty);','    const uint32_t real = wf_ty_common(lty, rty);\n    const uint32_t cty = kind == WF_TOK_PLUS ? (FLOATTY) : real;')),
                            (FPR,FPR.replace('cty, 0);\n    }','cty, 0);\n        result = cty != real ? wf_emit_cast_cold(eng, result, real, dst_reg) : result;\n    }'))]),
 'float-in-double-cc': (L,[(FPC,FPC.replace('    const uint32_t cty = wf_ty_common(lty, rty);','    const uint32_t cty = kind == WF_TOK_PLUS ? (DOUBLETY) : wf_ty_common(lty, rty);'))]),
 'double-in-float-opt': (B,[(W,W.replace('const WfArith a = wf_arith(fc->eng, tok, lty, rty);','WfArith a = wf_arith(fc->eng, tok, lty, rty);\n        const bool narrows = a.how == WF_ARITH_SCALAR && tok == WF_TOK_PLUS && wf_ty_is_f64(a.in);\n        a.in = narrows ? (FLOATTY) : a.in;')),
                             (SE,SE.replace('wf_b1_make_rval(id, a.out, 0u);','wf_b1_make_rval(narrows ? wf_b1_convert_id(fc, id, a.in, a.out) : id, a.out, 0u);'))]),
 'float-in-double-opt': (B,[(W,W.replace('const WfArith a = wf_arith(fc->eng, tok, lty, rty);','WfArith a = wf_arith(fc->eng, tok, lty, rty);\n        a.in = a.how == WF_ARITH_SCALAR && tok == WF_TOK_PLUS && wf_ty_is_float(a.in) ? (DOUBLETY) : a.in;\n        a.out = a.how == WF_ARITH_SCALAR && tok == WF_TOK_PLUS && wf_ty_is_float(a.in) ? a.in : a.out;'))]),
 'step-sign-opt': (B,[('ity, wf_ty_scalar(3u, uns)), size, back);','wf_ty_scalar(ity & 3u, false), wf_ty_scalar(3u, uns)), size, back);')]),
 'name-32-bits-opt': (O,[('    return wf_b1_emit_op2(fc, WF_IR_OP_PTRADD, WF_IR_TY_PTR, p, index);','''    if (true)
    {
        const uint32_t low = wf_b1_emit_op1(fc, WF_IR_OP_TRUNC, WF_IR_TY_I32, wf_b1_emit_op1(fc, WF_IR_OP_PTRTOINT, WF_IR_TY_I64, p));
        const uint32_t sum = wf_b1_emit_op2(fc, WF_IR_OP_ADD, WF_IR_TY_I32, low, wf_b1_emit_op1(fc, WF_IR_OP_TRUNC, WF_IR_TY_I32, index));
        return wf_b1_emit_op1(fc, WF_IR_OP_INTTOPTR, WF_IR_TY_PTR, wf_b1_emit_op1(fc, WF_IR_OP_SEXT, WF_IR_TY_I64, sum));
    }
    return wf_b1_emit_op2(fc, WF_IR_OP_PTRADD, WF_IR_TY_PTR, p, index);''')]),
}
def one(j):
    name,tree,out=j; f,edits=M[name]; d=f'{out}/{name}'; shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
    subprocess.run(f'cp -r {tree}/src {tree}/tools {d}/',shell=True,check=True); p=f'{d}/{f}'; s=open(p).read()
    for o,n in edits:
        if s.count(o)!=1: return name,f'edit not found {s.count(o)} times: {o[:80]}'
        s=s.replace(o,n.replace('FLOATTY',FL).replace('DOUBLETY',DB))
    open(p,'w').write(s); k='cc' if name.endswith('-cc') else 'opt'
    z='-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -std=gnu17 -O0 -w -Isrc'
    r=subprocess.run(f'clang {z} tools/wavefront/wf_{"cc" if k=="cc" else "opt_cc"}.c -o wf-{k} -lm',shell=True,cwd=d,capture_output=True,text=True)
    subprocess.run(f'rm -rf {d}/src {d}/tools',shell=True)
    return name,(r.stderr[:600] if r.returncode else f'{name}={d}/wf-{k}'+('' if k=='cc' else ' -O2'))
FL='wf_ty_float(false)'; DB='wf_ty_float(true)'
if __name__=='__main__':
    tree,out=sys.argv[1:3]; names=sys.argv[3:] or list(M)
    with mp.Pool(4) as pool:
        for n,r in pool.imap(one,[(n,tree,out) for n in names]): print(r)
