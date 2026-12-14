# h1.py: operand_ident_lparen's cold branch calls one noinline function for the three scans; bit_cast keeps its jump.
import sys
p = sys.argv[1] + '/src/buster/compiler/c_tape_expr.c'
s = open(p).read()
old = """                        if (cc->vtop->imm == TAPE_BUILTIN_PREFETCH)
                        {
                            tape_cc_prefetch_scan(cc, cc->vtop, pos + 1u);
                        }
                        else if (cc->vtop->imm >= TAPE_BUILTIN_ROW || cc->vtop->imm == TAPE_BUILTIN_LATE + CBUILTIN_FRAME_ADDRESS)
                        {
                            // (A row's integer constant expressions, for its immediate operands: tape_cc_builtin_row;
                            // __builtin_frame_address's level, tape_cc_builtin_frame_address.)
                            cc->vtop->sym = tape_cc_ice_scan(cc, pos + 1u);
                        }
                        else if (cc->vtop->imm == TAPE_BUILTIN_LATE + CBUILTIN_CPU_SUPPORTS)
                        {
                            // (Its argument's spelling: tape_cc_builtin_cpu_supports.)
                            cc->vtop->sym = tape_cc_literal_scan(cc, pos + 1u);
                        }
                        else
                        {"""
new = """                        if (cc->vtop->imm != TAPE_BUILTIN_BIT_CAST)
                        {
                            tape_cc_builtin_open_scan(cc, pos + 1u);
                        }
                        else
                        {"""
assert s.count(old) == 1; s = s.replace(old, new)
anchor = "static uint32_t tape_cc_type_name(TapeCC* cc);\n\n// __builtin_bit_cast's call opens (#4252)"
assert s.count(anchor) == 1
fn = """// The scans of a builtin's call that the operand loop's one cold test takes as the call opens, all but
// __builtin_bit_cast's (#4252), from `open`, its name's `(`: what the builtin's checks need of tokens the call's
// operands don't keep. One call from the loop: the three there kept a register of the loop's on the stack for each
// call it read.
static __attribute__((noinline, cold)) void tape_cc_builtin_open_scan(TapeCC* cc, uint32_t open)
{
    TapeValue* const callee = cc->vtop;
    if (callee->imm == TAPE_BUILTIN_PREFETCH)
    {
        tape_cc_prefetch_scan(cc, callee, open);
    }
    else if (callee->imm == TAPE_BUILTIN_LATE + CBUILTIN_CPU_SUPPORTS)
    {
        // (Its argument's spelling: tape_cc_builtin_cpu_supports.)
        callee->sym = tape_cc_literal_scan(cc, open);
    }
    else
    {
        // (A row's integer constant expressions, for its immediate operands: tape_cc_builtin_row; and
        // __builtin_frame_address's level, tape_cc_builtin_frame_address.)
        callee->sym = tape_cc_ice_scan(cc, open);
    }
}

"""
s = s.replace(anchor, fn + anchor)
open(p, 'w').write(s)
