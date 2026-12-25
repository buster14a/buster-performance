# bis.py TREE GROUPS...: switches groups of the feature's tests off in a copy of the tree
import sys
d=sys.argv[1]+'/src/buster/compiler/'; G=sys.argv[2:]
def ed(f,rs):
    p=d+f; s=open(p).read()
    for a,b,*n in rs:
        n=n[0] if n else 1
        assert s.count(a)==n,(f,a,s.count(a)); s=s.replace(a,b)
    open(p,'w').write(s)
W,L,D,P='c_wavefront_walk_body.c','c_wavefront_lower.c','c_wavefront_dead_code.c','c_wavefront_decl_phrase.c'
if 'jumps' in G: # what stands behind a jump or a block
    ed(W,[("if (BUSTER_UNLIKELY((uint8_t)ctrl_st != 255u && kinds[p] != WF_TOK_RBRACE && kinds[p] != WF_TOK_KW_CASE))","if (0)"),
          ("else if (BUSTER_UNLIKELY(nbd < closed_d && wf_unreached(eng)))","else if (0)")])
    ed(L,[("            if (BUSTER_UNLIKELY(wf_stmt_follows(kinds[p])))","            if (0)")])
if 'closers' in G: # the ends of statements without braces, of else and of loops
    ed(L,[("(uint64_t)(BUSTER_LIKELY(reached) ? p : wf_behind_stmt(eng, p, ctrl_sp))","(uint64_t)p",2),
          ("const bool reached = !wf_unreached_inline(eng);","const bool reached = true;"),
          ("const bool dead_step = BUSTER_UNLIKELY(wf_unreached(eng)) && wf_dead_step_begin_cold(eng, idx);","const bool dead_step = false;",3)])
if 'conds' in G: # known conditions of if, while and for
    ed(L,[("                if (!eng->dead)\n                {\n                    result |= (uint64_t)(holds ? BUSTER_WF_COND_ALWAYS : BUSTER_WF_COND_NEVER) << 32;\n                }\n                else if (!holds)","                if (!holds)")])
    ed(W,[("if (BUSTER_UNLIKELY(cond > UINT32_MAX))","if (0)")])
if 'ops' in G: # constant operands of && || ?:
    ed(L,[("BUSTER_UNLIKELY(wf_val_is_imm(vtop)) && wf_cond_push_known_cold(eng)","0"),
          ("BUSTER_UNLIKELY(wf_val_is_imm(vtop) || (saved & BUSTER_WF_SC_DECIDED) != 0u) && wf_sc_reduce_known_cold(eng, saved, sc, vtop, vtop_cc)","0"),
          ("BUSTER_UNLIKELY(wf_val_is_imm(vtop)) && wf_sc_push_known_cold(eng)","0")])
if 'stmtp' in G or 'noret' in G: # the start of each expression statement
    ed(W,[("    eng->stmt_p = p;\n","")])
if 'decl' in G or 'noret' in G: # noreturn's bit is never set
    ed('c_wavefront_base.h',[("static inline void wf_note_noreturn(WfEngine* eng, uint32_t p, uint8_t depth)\n{","static inline void wf_note_noreturn(WfEngine* eng, uint32_t p, uint8_t depth)\n{\n    (void)eng; (void)p; (void)depth;\n    if (eng != NULL) return;")])
    ed(P,[("effect |= WF_AMEMO_NORETURN;","effect |= 0u;"),("((f.words >> WF_FS_WORD_NORETURN) & 1u) != 0u ? BUSTER_WF_FUNC_NORETURN_BIT : 0u","0u")])
if 'call' in G or 'noret' in G: # the test at a call
    ed(L,[("BUSTER_WF_FUNC_NARROW_BIT | BUSTER_WF_FUNC_ALWAYS_INLINE_BIT | BUSTER_WF_FUNC_NORETURN_BIT)) == 0u","BUSTER_WF_FUNC_NARROW_BIT | BUSTER_WF_FUNC_ALWAYS_INLINE_BIT)) == 0u"),
          ("else if (BUSTER_UNLIKELY(wf_bind_sym_kind(bv) == WF_SYM_FUNC && (bv & BUSTER_WF_FUNC_NORETURN_BIT) != 0u))","else if (0)")])
