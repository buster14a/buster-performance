# mutants.py: plants one fault at a time in the allocator and says which tests catch it
import subprocess,os,shutil,sys,concurrent.futures as cf
S='/tmp/claude-0/s/038137940478/scratchpad'; T='/home/user/buster-6460'; F='src/buster/compiler/c_wavefront_opt_b2_soa.c'
src=open(T+'/'+F).read()
M=[
('control',None,None),
('no store in a block that needs one','    wf_b2_soa_add_move(c.stores != 0u ? list : NULL, arrives > store_at ? arrives : store_at, WF_B2_MOVE_STORE, v);\n','    wf_b2_soa_add_move(c.stores != 0u && arrives == 0u ? list : NULL, arrives > store_at ? arrives : store_at, WF_B2_MOVE_STORE, v);\n'),
('the store behind the first call','WF_B2_MOVE_STORE, v);\n    return c;','WF_B2_MOVE_STORE, v);\n    if (list != NULL && c.stores != 0u) { list->moves[list->count - 1u].at = first < to ? first : to - 1u; }\n    return c;'),
('no load back where two operations read it','                    wf_b2_soa_add_move(list, read_at, WF_B2_MOVE_LOAD, v);\n                    held = stretch;','                    held = stretch;'),
('no load at the end of the block','        wf_b2_soa_add_move(list, beside ? term - 1u : term, WF_B2_MOVE_LOAD, v);\n','        (void)beside;\n'),
('a read behind a call takes the register','                    wf_b2_soa_add_move(list, j, WF_B2_MOVE_SLOT, v);\n                }','                    (void)j;\n                }'),
('moves of variables one after the other','                    if (vmops[q].v_src0 == v && stretch != held)\n                    {\n                        c.stores = 1u;\n                        wf_b2_soa_add_move(list, q, WF_B2_MOVE_SLOT, v);\n                    }','                    if (vmops[q].v_src0 == v && stretch != held)\n                    {\n                        c.stores = 1u;\n                    }'),
('the load between a compare and its branch','const bool beside = term > from','const bool beside = term > from && to == UINT32_MAX'),
('prices without what only phis take','        *taken_count += phis ? wf_b2_soa_phis_behind(sf, out, over, b, row, flagged->taken + before) : 0u;','        *taken_count += phis && b == UINT32_MAX ? wf_b2_soa_phis_behind(sf, out, over, b, row, flagged->taken + before) : 0u;'),
('prices of the first calling blocks only','            const uint64_t stays = behind & ~(born[1u + q] & ~in[q]);\n','            const uint64_t stays = i == 0u ? behind & ~(born[1u + q] & ~in[q]) : 0u;\n'),
('a slot costs nothing for a second operand that no operation takes from it','    const uint32_t folds = _mm512_mask_cmpeq_epi32_mask(0x2222, _mm512_and_si512(v_head, _mm512_set1_epi32((int)memory)), _mm512_set1_epi32((int)((uint32_t)BUSTER_WF_VMOP_F_SPILL_FOLD << 24)));','    const uint32_t folds = _mm512_mask_cmpeq_epi32_mask(0x2222, _mm512_and_si512(v_head, _mm512_set1_epi32((int)(memory & 0u))), _mm512_set1_epi32(0));'),
('the walk forgets a value that ends in its block','            c.last += folds ? 0u : 1u;\n                read_at = UINT32_MAX;','            read_at = UINT32_MAX;'),
('an edge back is forgotten','        rows->heads[s0] |= (uint8_t)((rpo_num[s0] <= place ? 1u : 0u) & one);','        rows->heads[s0] |= 0u;'),
('a write behind another block\'s','        at[behind] = at[behind] > 1u ? at[behind] : 1u;','        at[behind] = at[behind];'),
('NEW a loser always goes to its slot','            const uint32_t its_room = (uint32_t)wf_b2_soa_gpr_allowed_lut[rs->gpr_haz[l] & 6u] & destroyed & since;\n','            const uint32_t its_room = (uint32_t)wf_b2_soa_gpr_allowed_lut[rs->gpr_haz[l] & 6u] & destroyed & since & 0u;\n'),
('NEW nobody gives up a register that calls destroy','    for (uint32_t todo = (can & ~busy) != 0u ? 0u : can; todo != 0u; todo &= todo - 1u)\n','    for (uint32_t todo = (can & ~busy) != 0u ? 0u : 0u & can; todo != 0u; todo &= todo - 1u)\n'),
('NEW a loser gets a register that another value has had since','[rs->gpr_haz[l] & 6u] & destroyed & since;\n','[rs->gpr_haz[l] & 6u] & destroyed & (since | 0xFFFFu);\n'),
('NEW the end of a value that moved is forgotten','                            ends[rs->over.moved] = ends[rs->over.moved_from];\n','                            ends[rs->over.moved] = s;\n'),
('NEW the register of a value that moved is free','                            gpr_busy |= UINT32_C(1) << rs->over.moved;\n',''),
('NEW a value that moved is not on the list','        if (BUSTER_UNLIKELY(rs->over.moved_any))\n','        if (BUSTER_UNLIKELY(rs->over.moved_any && nv == 0u))\n'),
('NEW a loser over a division gets rax or rdx','(uint32_t)wf_b2_soa_gpr_allowed_lut[rs->gpr_haz[l] & 6u] & destroyed & since;','(uint32_t)wf_b2_soa_gpr_allowed_lut[rs->gpr_haz[l] & 0u] & destroyed & since;'),
('NEW the value that leaves such a register keeps it','                const uint32_t ov = gpr_val[spared];\n                val_reg[ov] = BUSTER_WF_B2_REG_NONE;\n','                const uint32_t ov = gpr_val[spared];\n'),
('NEW another register is saved only for its own price','(room == 0u && wf_b2_soa_spare(sf, ctx, out, rs, gpr_val, busy, hz, &from) > cost - keep)','(room == 0u && wf_b2_soa_spare(sf, ctx, out, rs, gpr_val, busy, hz, &from) > cost - keep && cost == 0u)'),
('NEW the table of all values has another price','    memset(rs->over.every, 0, ((size_t)sf->val_count + 1u) * sizeof(uint32_t));\n','    memset(rs->over.every, 1, ((size_t)sf->val_count + 1u) * sizeof(uint32_t));\n'),
('DEPTH the flag instead of the search says which cycles are loops','    const bool all = !ctx->only_loops;\n','    const bool all = (fn->flags & BUSTER_WF_IR_FN_HAS_IRREDUCIBLE) != 0u && ctx != NULL;\n'),
('DEPTH a block has a turn less','_mm512_mask_cmpge_epu32_mask(lanes, v_depths, _mm512_set1_epi32((int)depth))','_mm512_mask_cmpgt_epu32_mask(lanes, v_depths, _mm512_set1_epi32((int)depth))'),
('DEPTH another cycle than a loop has no more turns','k < count && (changed || !all) &&','k < count && (!all || (changed && count == 0u)) &&'),
]
def one(m):
    k,(name,a,b)=m; D=S+'/step4/mut%d'%k; shutil.rmtree(D,ignore_errors=True); os.makedirs(D+'/build')
    subprocess.run('cd %s && tar cf - --exclude=./.git --exclude=./build . | tar xf - -C %s'%(T,D),shell=True,check=True)
    if a is not None and a!=b:
        if src.count(a)!=1: return '%-75s NOT PLANTED: %d places'%(name,src.count(a))
        open(D+'/'+F,'w').write(src.replace(a,b))
    r=subprocess.run([S+'/step4/b2t.sh',D],capture_output=True,text=True)
    if not os.path.exists(D+'/build/wf_opt_b2_test'): return '%-75s NOT BUILT %s'%(name,(r.stdout+r.stderr)[:300])
    t=D+'/build/wf_opt_b2_test'; out=[]
    for n,c in (('by hand',[t,'--self-test','--quiet']),('exec',[t,'--exec']),('verify lvm',[t,'--dump',S+'/dumps/lvm.wfir','--verify']),('verify sqlite3',[t,'--dump',S+'/dumps2/sqlite3.wfir','--verify'])):
        try: q=subprocess.run(c,capture_output=True,text=True,errors='replace',timeout=60)
        except subprocess.TimeoutExpired: out.append(n+': no end'); continue
        if q.returncode!=0:
            L=[l for l in (q.stdout+q.stderr).split('\n') if 'FAIL' in l]; out.append('%s: %d, %s'%(n,len(L),L[0].split('FAIL')[1].strip(' :')[:90] if L else 'exit %d'%q.returncode))
    shutil.rmtree(D,ignore_errors=True)
    return '%-75s %s'%(name,('CAUGHT  '+' | '.join(out)) if out else 'not caught')
W=[(k,m) for k,m in enumerate(M) if len(sys.argv)<2 or any(x in m[0] for x in sys.argv[1:])]
with cf.ThreadPoolExecutor(4) as ex:
    for l in ex.map(one,W): print(l,flush=True)
