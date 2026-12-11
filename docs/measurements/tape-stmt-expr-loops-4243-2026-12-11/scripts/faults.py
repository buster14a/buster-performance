import sys
faults = {
 'F1': ('src/buster/compiler/c_tape_stmt_loops.c', '''            else
            {
                tape_cc_jump_back(cc, loop->top);
            }''', '''            else
            {
                loop->chain = tape_cc_jump(cc, loop->chain);
            }'''),
 'F2': ('src/buster/compiler/c_tape_stmt_loops.c', '''    tape_cc_jump_back(cc, op->a);
    tape_cc_patch_chain(cc, op->b''', '''    (void)op->a;
    tape_cc_patch_chain(cc, op->b'''),
 'F3': ('src/buster/compiler/c_tape_stmt_loops.c', 'tape_cc_patch_chain(cc, c->undo_mark, tape_cc_here(cc));', 'tape_cc_patch_chain(cc, c->undo_mark, c->top);'),
 'F4': ('src/buster/compiler/c_tape_stmt_loops.c', '''    tape_cc_patch_chain(cc, c->chain, tape_cc_here(cc));
    if (c->kind == TAPE_SC_FOR_BODY)''', '''    tape_cc_patch_chain(cc, c->chain, c->top);
    if (c->kind == TAPE_SC_FOR_BODY)'''),
 'F5': ('src/buster/compiler/c_tape_stmt_loops.c', '''        tape_cc_spill_all(cc, cc->values + 1, cc->vtop);
        tape_cc_expect(cc, TAPE_LPAREN''', '''        (void)tape_cc_spill_all;
        tape_cc_expect(cc, TAPE_LPAREN'''),
 'F6': ('src/buster/compiler/c_tape_sequence.c', '''                    tape_seq_full(p, condition, semicolon_at, f->depth + 1u);''', '''                    p->failed |= false;'''),
 'F7': ('src/buster/compiler/c_tape_sequence.c', '''                        tape_seq_full(p, at + 2u, f->close, f->depth + 1u);''', '''                        p->failed |= false;'''),
 'F8': ('src/buster/compiler/c_tape_sequence.c', '''                    tape_seq_full(p, semicolon_at + 1u, f->close, f->depth + 1u);''', '''                    p->failed |= false;'''),
 'F9': ('src/buster/compiler/c_tape_stmt_loops.c', '''    if (c->chain != 0)
    {
        tape_cc_patch_chain(cc, c->chain, tape_cc_here(cc));''', '''    if (c->chain != 0)
    {
        tape_cc_patch_chain(cc, c->chain, c->top);'''),
}
name = sys.argv[1]
path, old, new = faults[name]
s = open(path).read()
assert s.count(old) == 1, (name, s.count(old))
open(path, 'w').write(s.replace(old, new))
