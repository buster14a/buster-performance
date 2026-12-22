# run in a tree that has #6069 and #5830: the expanded body's own push count
p='src/buster/compiler/c_wavefront_always_inline.c'
s=open(p).read()
def r(a,b):
    global s
    assert s.count(a)==1,(s.count(a),a); s=s.replace(a,b)
r('''the value is taken as a call's is. A return from a statement expression (blocks) leaves the registers that it pushed on
// the stack, where a function's own `leave` drops them, so rsp is put back.
''','''the value is taken as a call's is. A return pops what the body's statement expressions pushed, and not what waits around the
// call (#6051).
''')
r('uint32_t ty, bool blocks, uint8_t dst)','uint32_t ty, uint8_t dst)')
r('''    const int32_t rsp_slot = blocks ? wf_frame_sub(eng, 8u) : 0;
    if (blocks)
    {
        wf_em_d(eng, WF_MOP_STORE_DISP | (3u << 6), WF_REG_RSP, WF_REG_RBP, rsp_slot);
    }
''','''    const uint32_t saved_push_bytes = eng->push_bytes;
    const WfStmtExprScope* const saved_stmt_expr = eng->stmt_expr;
    eng->push_bytes = 0u;
    eng->stmt_expr = NULL;
''')
r('''    if (blocks)
    {
        wf_em_d(eng, WF_MOP_LOAD_DISP | (3u << 6), WF_REG_RSP, WF_REG_RBP, rsp_slot);
    }
''','''    eng->push_bytes = saved_push_bytes;
    eng->stmt_expr = saved_stmt_expr;
''')
r('d->ret_ty, (f->flags & WF_AI_BLOCKS) != 0u, dst)','d->ret_ty, dst)')
r('''    WF_AI_BLOCKS = 0x400u,  // a statement expression, which a `return` may leave
''','')
i=s.index('        const __m512i next = _mm512'); j=s.index('                     : 0u;\n',i)+len('                     : 0u;\n')
s=s[:i]+s[j:]
open(p,'w').write(s)
