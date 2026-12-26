# mutants.py: plants one fault at a time in the allocator and says which tests catch it
import subprocess,os,shutil,sys,concurrent.futures as cf
S='/tmp/claude-0/s/038137940478/scratchpad'; T='/dev/shm/mutsrc'; F='src/buster/compiler/c_wavefront_opt_b2_soa.c'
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
('prices of the first calling block of a batch only','                _mm512_storeu_si512((void*)(row + 1u + q), v_stays);\n','                _mm512_storeu_si512((void*)(row + 1u + q), i == 0u ? v_stays : _mm512_setzero_si512());\n'),
('the same where the rows have one word','            const uint64_t stays = behind & ~(born[1] & ~in[0]);\n','            const uint64_t stays = i == 0u ? behind & ~(born[1] & ~in[0]) : 0u;\n'),
('FAST the table has only the first 2048 values','        words[(v >> 5) & 63u] |= ','        words[(v >> 5) & 63u] |= v >= 2048u ? 0u : '),
('FAST the names that share a bit stay','        count = flagged->bits.exact ? count : wf_b2_soa_drop_refs(vmops, number, refs, ref_in, count);\n',''),
('FAST what those add to number 0 stays','    rs->over.slot[0] = 0u; // where the ones without a number that passed added theirs\n',''),
('FAST eight words of the first block behind only','_mm512_maskz_loadu_epi64(words, (const void*)(rows + (size_t)to[blk->succ_count > 1u ? 1u : 0u] * stride)));','_mm512_setzero_si512());'),
('FAST a row ends after eight words','            for (uint32_t q = 0u; q < stride; q += 8u)\n            {\n                const __mmask8 words = (__mmask8)(stride - q < 8u ? (1u << (stride - q)) - 1u : 0xFFu);\n                const __m512i v_marks','            for (uint32_t q = 0u; q < 8u; q += 8u)\n            {\n                const __mmask8 words = (__mmask8)(stride - q < 8u ? (1u << (stride - q)) - 1u : 0xFFu);\n                const __m512i v_marks'),
('FAST what ends in a block is not looked at','                v_ends = _mm512_ternarylogic_epi64(v_ends, _mm512_and_si512(v_marks, v_in), v_stays, 0xF4);','                v_ends = _mm512_ternarylogic_epi64(v_ends, _mm512_and_si512(v_marks, v_in), v_stays, 0xF0);'),
('FAST a block that a value ends in has no moves','                v_any = _mm512_or_si512(v_any, _mm512_ternarylogic_epi64(v_on, v_wanted, _mm512_maskz_loadu_epi64(words, (const void*)(live + (size_t)b * stride + q)), 0xF8));','                v_any = _mm512_or_si512(v_any, v_on);'),
('FAST a copied block loses its last operation','            count += copied;\n','            count += copied - (k == list->count && copied > 2u ? 1u : 0u);\n'),
('FAST a slot that an operation reads replaces the slots of others','                _mm512_mask_storeu_epi32((void*)(ops + count - 1u), reads, _mm512_set1_epi32((int)(nval + 1u + rs->over.number[move.val])));\n','                _mm512_mask_storeu_epi32((void*)(ops + count - 1u), 0x00FFu, _mm512_mask_mov_epi32(v_op, reads, _mm512_set1_epi32((int)(nval + 1u + rs->over.number[move.val]))));\n'),
('FAST a kept value is missed when 64 others start in front of it','            for (uint32_t k = 0u; k < nv; k += 64u)\n            {\n                const uint32_t left = nv - k;\n','            for (uint32_t k = 0u; k < nv; k += 65u)\n            {\n                const uint32_t left = nv - k;\n'),
('a slot costs nothing for a second operand that no operation takes from it','    return _mm512_maskz_mov_epi32((__mmask16)(result | ~(folds | free_read)), v_weight);\n','    return _mm512_maskz_mov_epi32((__mmask16)(result | ~((folds & 0u) | free_read)), v_weight);\n'),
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
('NEW the table of all values has another price','        wf_b2_soa_ra_add_slots(sf, ctx, out, rs, every, true);\n','        memset(every, 1, ((size_t)sf->val_count + 1u) * sizeof(uint32_t));\n        wf_b2_soa_ra_add_slots(sf, ctx, out, rs, every, true);\n'),
('JOIN a value read later is not made anywhere','            rows->writes[inst_bb[v]] |= UINT64_C(1) << bit;\n','            rows->writes[inst_bb[v]] |= 0u;\n'),
('JOIN a value is not made anywhere','                rows.writes[first != 0u ? made_in : nb] |= mark;\n','                rows.writes[first != 0u ? made_in : nb] |= 0u;\n'),
('JOIN a value read later forgets its bit','            rows->ids[v] = bit;\n',''),
('JOIN a value forgets its bit','                ids[v] = bit;\n                vals[count] = v;','                vals[count] = v;'),
('JOIN a bit forgets its value','                vals[count] = v;\n','                vals[64u] = v;\n'),
('JOIN a bit given later forgets its value','            rows->vals[bit] = v;\n',''),
('JOIN a 65th value read later is overlooked','            rows->ids = NULL; // one too many\n','            return true;\n'),
('JOIN a 65th value is overlooked','            rows.ids = count <= 64u ? ids : NULL;\n','            rows.ids = ids;\n'),
('JOIN what comes behind the 65th value is not read','        for (; u < xacc->up_cnt; u += 1u)\n        {\n            const uint32_t h','        for (; u < xacc->up_cnt && ids == NULL; u += 1u)\n        {\n            const uint32_t h'),
('JOIN values stay in the rows of the variables','                in[b] &= rows.homes;\n','                (void)b;\n'),
('JOIN a loop does not share its header\'s values','                in[out->layout[ri]] |= in[ctx->loops.from[ri]] & ~rows.homes;\n','                (void)ri;\n'),
('JOIN a loop shares its header\'s variables, too','in[ctx->loops.from[ri]] & ~rows.homes;','in[ctx->loops.from[ri]];'),
('JOIN the shares are given in the wrong order','                in[out->layout[ri]] |= in[ctx->loops.from[ri]] & ~rows.homes;\n','                in[out->layout[out->rpo_count - 1u - ri]] |= in[ctx->loops.from[out->rpo_count - 1u - ri]] & ~rows.homes;\n'),
('JOIN also with two entries','const bool all = !phis && xacc->up_cnt != 0u && (!loops || ctx->loops.from != NULL);','const bool all = !phis && xacc->up_cnt != 0u;'),
('JOIN variables do not go over an edge back','    const uint32_t to = (changed & rows->homes) != 0u ? UINT32_MAX : place;\n','    const uint32_t to = place;\n    (void)changed;\n'),
('JOIN values that changed give nobody another turn','    const uint32_t to = (changed & rows->homes) != 0u ? UINT32_MAX : place;\n','    const uint32_t to = (changed & rows->homes) != 0u ? UINT32_MAX : 0u;\n    (void)place;\n'),
('JOIN only the first 63 variables count','.homes = homes < 64u ? (UINT64_C(1) << homes) - 1u : ~UINT64_C(0),','.homes = homes < 64u ? (UINT64_C(1) << homes) - 1u : ~UINT64_C(0) >> 1,'),
('JOIN only the first 16 variables have their bits','        for (uint32_t h = 0u; h < homes; h += 16u)\n','        for (uint32_t h = 0u; h < 16u; h += 16u)\n'),
('JOIN a later read of a block that had its turn is forgotten','                if (at != b && its >= from)\n','                if (at != b && its > from + 1u)\n'),
('JOIN the values of the bits are not kept','            keep = behind_vals;\n','            keep = behind_vals < behind_in ? behind_vals : behind_in;\n'),
('JOIN the variables\' rows are not kept','            keep = ctx->home_in != NULL ? behind_in : saved;\n','            keep = behind_in < saved ? behind_in : saved;\n'),
('ORDER by value in front of the kind','    return (uint64_t)move->at << 34 | (uint64_t)move->kind << 32 | move->val;\n','    return (uint64_t)move->at << 34 | (uint64_t)move->val << 2 | move->kind;\n'),
]
def one(m):
    k,(name,a,b)=m; D='/dev/shm/mj%d'%k; shutil.rmtree(D,ignore_errors=True); os.makedirs(D+'/build')
    subprocess.run('cd %s && tar cf - --exclude=./.git --exclude=./build . | tar xf - -C %s'%(T,D),shell=True,check=True)
    if a is not None and a!=b:
        if src.count(a)!=1: return '%-75s NOT PLANTED: %d places'%(name,src.count(a))
        open(D+'/'+F,'w').write(src.replace(a,b))
    r=subprocess.run([S+'/step4/b2t.sh',D],capture_output=True,text=True)
    if not os.path.exists(D+'/build/wf_opt_b2_test'): return '%-75s NOT BUILT %s'%(name,(r.stdout+r.stderr)[:300])
    t=D+'/build/wf_opt_b2_test'; out=[]
    for n,c in (('by hand',[t,'--self-test','--quiet']),('exec',[t,'--exec']),('verify lvm',[t,'--dump',S+'/dumps/lvm.wfir','--verify']),('verify sqlite3',[t,'--dump',S+'/dumps2/sqlite3.wfir','--verify'])):
        try: q=subprocess.run(c,capture_output=True,text=True,errors='replace',timeout=400)
        except subprocess.TimeoutExpired: out.append(n+': no end'); continue
        if q.returncode!=0:
            L=[l for l in (q.stdout+q.stderr).split('\n') if 'FAIL' in l]; out.append('%s: %d, %s'%(n,len(L),L[0].split('FAIL')[1].strip(' :')[:90] if L else 'exit %d'%q.returncode))
    shutil.rmtree(D,ignore_errors=True)
    return '%-75s %s'%(name,('CAUGHT  '+' | '.join(out)) if out else 'not caught')
W=[(k,m) for k,m in enumerate(M) if len(sys.argv)<2 or any(x in m[0] for x in sys.argv[1:])]
with cf.ThreadPoolExecutor(4) as ex:
    for l in ex.map(one,W): print(l,flush=True)
