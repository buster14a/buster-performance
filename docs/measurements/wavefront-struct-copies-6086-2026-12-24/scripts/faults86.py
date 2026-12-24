# faults86.py TREE [N...]: takes one condition at a time out of #6086's code in a copy of TREE, and says which tests notice.
import subprocess,sys,os,shutil
tree=sys.argv[1]; only=[int(x) for x in sys.argv[2:]]; W=os.environ.get('FW','/home/user/w/fault86')
S='src/buster/compiler/c_wavefront_opt_b2_soa.c'; E='src/buster/compiler/c_wavefront_opt_emit.c'; L='src/buster/compiler/c_wavefront_opt_b2_layout.h'; I='src/buster/compiler/c_wavefront_opt_ir.h'; B='src/buster/compiler/c_wavefront_opt_b1_common.c'
faults=[
('a source may be written before it is read',S,"ctx->inst_bb[v] == b && v < i && wf_b2_soa_no_bar_between(live_bar_bits, v, i);\n}\n\n// Whether the registers","ctx->inst_bb[v] == b && v < i && live_bar_bits != NULL;\n}\n\n// Whether the registers"),
('a source may have two readers',S,"    return sf->op[v] == WF_IR_OP_AGG_LOAD && ctx->use_cnt[v] == 1u &&","    return sf->op[v] == WF_IR_OP_AGG_LOAD && ctx->use_cnt[v] >= 1u &&"),
('a source may be in another block',S,"    return sf->op[v] == WF_IR_OP_AGG_LOAD && ctx->use_cnt[v] == 1u && ctx->inst_bb[v] == b","    return sf->op[v] == WF_IR_OP_AGG_LOAD && ctx->use_cnt[v] == 1u && ctx->inst_bb[v] <= b"),
('registers may hold more than the structure',S,"    return wf_ir_abi_reg_bytes(cls) != 0u && wf_ir_abi_reg_bytes(cls) <= size;","    return wf_ir_abi_reg_bytes(cls) != 0u;"),
('a ymm argument may come from the frame',S,"wf_b2_soa_regs_fit(cls, size) && wf_ir_abi_part_bytes(cls) <= 16u &&","wf_b2_soa_regs_fit(cls, size) &&"),
('a constant address may be loaded through',S,"        ok = op == WF_IR_OP_ALLOCA || wf_b2_soa_op_remat_lut[op] != 1u;\n","        ok = op != WF_IR_OP_COUNT;\n"),
('a variable may be volatile',S,"size == count && (sf->flags[i] & BUSTER_WF_IR_F_VOLATILE) == 0u &&","size == count &&"),
('what arrives may have two readers',S,"              ctx->use_cnt[v] == 1u && ctx->inst_bb[v] == b && v < i;\n    // A parameter","              ctx->use_cnt[v] >= 1u && ctx->inst_bb[v] == b && v < i;\n    // A parameter"),
('what arrives may be stored in another block',S,"              ctx->use_cnt[v] == 1u && ctx->inst_bb[v] == b && v < i;\n    // A parameter","              ctx->use_cnt[v] == 1u && ctx->inst_bb[v] <= b && v < i;\n    // A parameter"),
("a parameter's variable may be used before",S,"        ok = param ? sf->op0[j] != to && sf->op1[j] != to && sf->op2[j] != to && (wf_b2_soa_op_uses[sf->op[j]] & 8u) == 0u\n","        ok = param ? sf->op0[j] != UINT32_MAX - 1u\n"),
("a result's variable may be used before",S,"                   : uses_memory[sf->op[j]] == 0u;\n","                   : uses_memory[sf->op[j]] < 2u;\n"),
('a parameter may go to a part of a variable',S,"    return ok && (!param || sf->op[to] == WF_IR_OP_ALLOCA);\n","    return ok;\n"),
('the place is that of the variable below',S,"            ctx->alloca_off[from] = (uint32_t)-to.disp;\n","            ctx->alloca_off[from] = (uint32_t)-to.disp + 16u;\n"),
('an argument comes from the first half twice',S,"from.disp + (agg || half ? (int32_t)(8u * part) : 0), how);","from.disp + (half ? (int32_t)(8u * part) : 0), how);"),
('a member is read from the start of its variable',S,"        p.disp = wf_b2_soa_match_addr_slow(sf, ctx, ctx->alloca_off, folded, match_bits, b, ptr).disp;\n","        p.disp = wf_b2_soa_match_addr_slow(sf, ctx, ctx->alloca_off, folded, match_bits, b, ptr).disp;\n        p.disp = -(int32_t)ctx->alloca_off[object];\n"),
('the load of a direct argument stays, too',S,"            wf_b2_soa_fold(folded, match_bits, av);\n            ctx->use_cnt[av] = 0u;\n","            ctx->use_cnt[av] = 0u;\n"),
('the store of what landed stays, too',S,"            use_cnt[from] = 0u;\n            wf_b2_soa_fold(folded, match_bits, i);\n","            use_cnt[from] = 0u;\n"),
('a structure on the stack comes from its copy\'s address',S,": (WfB2SoaPlace){ .base = sf->op0[av] };",": (WfB2SoaPlace){ .base = av };"),
('a copy of 12 bytes moves 8',E,"        const uint32_t from = piece > left ? count - piece : at;\n        wf_ke_load(e, (uint8_t)piece, m.dst_reg","        const uint32_t from = piece > left ? count - piece : at;\n        if (count == 12u && at != 0u) { break; }\n        wf_ke_load(e, (uint8_t)piece, m.dst_reg"),
('all copies move 16 at a time',L,"    return count > 32u || (count >= 16u && piece >= 16u) ? 16u : 8u;\n","    return count >= 16u || piece > 16u ? 16u : 8u;\n"),
('all copies move 8 at a time',L,"    return count > 32u || (count >= 16u && piece >= 16u) ? 16u : 8u;\n","    return count > 32u || piece > 16u ? 16u : 8u;\n"),
('B2 looks at one row of a vector\'s copy alone',S,"                piece |= wf_ir_aux_hi(sf->imm_u64[from]);\n",""),
('B1 marks aligned vectors alone',B,"    const bool whole = wf_b1_copy_align(fc, wty) >= 16u || wf_ty_is_vector(fc->eng, wty);\n","    const bool whole = wf_b1_copy_align(fc, wty) >= 16u;\n"),
('a parameter is copied first',S,"    bool ok = (param || called) && wf_b2_soa_regs_fit(cls, size)","    bool ok = called && wf_b2_soa_regs_fit(cls, size)"),
('a result is copied first',S,"    bool ok = (param || called) && wf_b2_soa_regs_fit(cls, size)","    bool ok = param && wf_b2_soa_regs_fit(cls, size)"),
('arguments are copied first',S,"        if (agg && (in_regs ? wf_b2_soa_loads_source(","        if (agg && !in_regs && (in_regs ? wf_b2_soa_loads_source("),
]
if only==[0]: print(len(faults)); sys.exit()
sh=lambda c,**k: subprocess.run(c,capture_output=True,**k)
host=[h for h in sh("BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=vector ./build.sh print-host-flags",shell=True,cwd=tree).stdout.decode().split('\0') if h]
P=tree+'/tests/wavefront/opt_exec/'; os.makedirs(W,exist_ok=True)
sh(['clang','-w','-O1',P+'struct_copies.c','-o',W+'/want']); want=sh([W+'/want']).stdout
def program(flags):
    c=sh([W+'/drv','-O2','-w','--opt-strict',*flags,'-c',P+'struct_copies.c','-o',W+'/x.o'],timeout=60)
    if c.returncode: return 'refused: '+c.stderr.decode(errors='replace').strip().split('\n')[-1][-110:] if c.returncode>0 else f'the compiler dies ({-c.returncode})'
    if sh(['clang',W+'/x.o','-o',W+'/x','-lm']).returncode: return 'does not link'
    try: g=sh([W+'/x'],timeout=20); return 'same' if g.stdout==want and g.returncode==0 else f'wrong output (exit {g.returncode})'
    except subprocess.TimeoutExpired: return 'does not end'
def generated():
    try: g=sh([W+'/b2t','--exec','--inputs','40'],timeout=200)
    except subprocess.TimeoutExpired: return 'does not end'
    if g.returncode==0: return 'same'
    o=(g.stdout+g.stderr).decode(errors='replace').split('\n')
    return next((l[l.index('FAIL'):][:150] for l in o if 'FAIL' in l),f'exit {g.returncode}')
def shape():
    c=sh([W+'/drv','-O2','-w','-std=gnu17','-c',P+'struct_copies.c','-o',W+'/x.o'],timeout=60); bad=[]
    for name,want_stores,vectors in (('read_at',2,False),('through',6,False),('put',4,False),('whole',0,True)):
        o=[l for l in sh(['objdump','--disassemble='+name,'--no-show-raw-insn',W+'/x.o']).stdout.decode().split('\n') if '\t' in l]
        wide=[l for l in o if '%xmm' in l]; stores=[l for l in o if '%xmm' not in l and ',' in l and '(%rbp)' in l[l.rindex(','):]]
        if len(stores)!=want_stores or bool(wide)!=vectors: bad.append(f'{name} {len(stores)} stores, {len(wide)} vector')
    return 'same' if not bad else ', '.join(bad)
T=W+'/tree'; shutil.rmtree(T,ignore_errors=True); shutil.copytree(tree,T,ignore=shutil.ignore_patterns('.git','build','docs'))
for n,(name,f,a,b) in enumerate([('CONTROL, no fault',S,'','')]+faults,0):
    if only and n not in only and n!=0: continue
    t=open(f'{tree}/{f}').read()
    if a and t.count(a)!=1: print(f'{n}: {name}: NOT AS EXPECTED, {t.count(a)} times',flush=True); continue
    open(f'{T}/{f}','w').write(t.replace(a,b) if a else t)
    c=sh(['clang','-O1',*host,'-fno-strict-aliasing','-w','-fno-pie','-static','-Wl,--wrap=__register_frame_info','-Wl,--wrap=__deregister_frame_info','-Wl,-e,wf_cc_start','-Isrc','tools/wavefront/wf_opt_cc.c','-o',W+'/drv'],cwd=T)
    d=sh(['clang','-std=c17','-O1',*host,'-fno-strict-aliasing','-w','-Isrc','-Itools/wavefront','tools/wavefront/wf_opt_b2_test.c','-o',W+'/b2t','-lm'],cwd=T)
    shutil.copy(f'{tree}/{f}',f'{T}/{f}')
    if c.returncode or d.returncode: print(f'{n}: {name}: build: {(c.stderr+d.stderr).decode()[:300]}',flush=True); continue
    try: r=[program([]),program(['--opt-verify']),generated(),shape()]
    except subprocess.TimeoutExpired: r=['the compiler does not end','','','']
    caught=[x for x in r if x not in ('same','')]
    if n==0 and caught: print('THE CONTROL IS NOT CLEAN:',caught,flush=True); sys.exit(1)
    print(f'{n}: {name}: '+('NOT CAUGHT' if not caught else 'caught: '+' | '.join(f'{k}: {x}' for k,x in zip(('program','checked','generated','object'),r) if x not in ('same',''))),flush=True)
