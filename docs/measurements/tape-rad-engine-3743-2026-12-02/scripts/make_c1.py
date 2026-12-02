#!/usr/bin/env python3
# The first commit's c_tape_front.c from the final one: without the object-like expansions kept from their second use
# (FrontMacro.copied, front_kept_later, front_engine_kept's first branch, front_expand_fast's condition).
# Usage: make_c1.py IN OUT
import sys
s = open(sys.argv[1]).read()
def rep(old, new):
    global s
    assert s.count(old) == 1, (old[:100], s.count(old))
    s = s.replace(old, new)
rep("""    uint8_t parameter_count;
    uint8_t copied;        // an object-like one's kept expansion was copied at a later use (front_kept_later)
    uint8_t flags;         // BUSTER_FRONT_MACRO_*
    uint8_t saved_kind;    // the slot's kind before the definition (TAPE_IDENT or a keyword's)
};
_Static_assert(BUSTER_FRONT_PARAMETERS <= 255u, "a macro's parameters are counted in a byte");""", """    uint16_t parameter_count;
    uint8_t flags;         // BUSTER_FRONT_MACRO_*
    uint8_t saved_kind;    // the slot's kind before the definition (TAPE_IDENT or a keyword's)
};""")
rep("""// A macro's cache_count once the engine has expanded it this epoch with nothing made: what is kept for it is made at
// its next use. An object-like macro's expansion, where its body invokes a function-like macro and none of its kept
// expansions has been copied at a later use (front_kept_later): kept at its first use, an X-macro list used once
// between its X's #define and #undef was expanded twice, the first time by a trial, whose engine takes neither the
// inert runs nor the plans (the RAD Debugger's 66 object-like lists, DW_ExprOp_XList's 300 entries among them, #3743).
// A function-like macro's plan for its uses inside lists (front_engine_plan), where an invocation used once paid for
// a trial and the use.
""", """// A macro's cache_count once the engine has expanded it this epoch with nothing made: what is kept for it is made at
// its next use. A function-like macro's plan for its uses inside lists (front_engine_plan), where an invocation used
// once paid for a trial and the use.
""")
rep("""            macro->parameter_count = (uint8_t)parameter_count;""", """            macro->parameter_count = (uint16_t)parameter_count;""")
rep(""".parameter_count = (uint8_t)parameter_count, .flags = flags };""", """.parameter_count = (uint16_t)parameter_count, .flags = flags };""")
start = s.index("// Whether an object-like macro's first use this epoch is the engine's, with nothing kept yet (BUSTER_FRONT_CACHE_SEEN):")
end = s.index("// An object-like macro met where the engine's tokens go straight to the tape (no invocation is collecting them): the")
s = s[:start] + s[end:]
rep("""    else if ((macro->flags & (BUSTER_FRONT_MACRO_FUNCTION | BUSTER_FRONT_MACRO_BUILTIN)) == 0 && macro->cache_epoch != F->epoch && front_kept_later(F, m))
    {
        // Its first use this epoch, kept later: the engine substitutes it, and keeps nothing yet.
        F->macros[m].cache_epoch = F->epoch;
        F->macros[m].cache_count = BUSTER_FRONT_CACHE_SEEN;
    }
    else if ((macro->flags & (BUSTER_FRONT_MACRO_FUNCTION | BUSTER_FRONT_MACRO_BUILTIN)) == 0 && (macro->cache_epoch != F->epoch || macro->cache_count == BUSTER_FRONT_CACHE_SEEN))
    {
        // None kept this epoch, and used before: the engine substitutes it now, and its expansion is kept once the
        // engine is done with the text's use it is part of (front_expand_hit). A macro used only inside other macros,
        // as the RAD Debugger's rd_regs_lit_init_top is inside rd_cmd (55 uses of rd_regs() each), was substituted
        // every time.
""", """    else if ((macro->flags & (BUSTER_FRONT_MACRO_FUNCTION | BUSTER_FRONT_MACRO_BUILTIN)) == 0 && macro->cache_epoch != F->epoch)
    {
        // None kept this epoch: the engine substitutes it now, and its expansion is kept once the engine is done with
        // the text's use it is part of (front_expand_hit). A macro used only inside other macros, as the RAD
        // Debugger's rd_regs_lit_init_top is inside rd_cmd (55 uses of rd_regs() each), was substituted every time.
""")
rep("""            tape->count += macro->cache_count;
            F->macros[m].copied = 1;
            done = true;""", """            tape->count += macro->cache_count;
            done = true;""")
rep("""        // (A first use this epoch of one kept later is the engine's, which marks it seen: its expansion is kept at the
        // next.)
        const bool made = F->macros[m].cache_epoch == F->epoch && F->macros[m].cache_count != BUSTER_FRONT_CACHE_SEEN;
        if ((F->macros[m].cache_epoch == F->epoch || !front_kept_later(F, m)) && front_macro_isolated(F, m) && front_tape_reserve(F, F->macros[m].cache_count))
        {
            F->macros[m].copied = (uint8_t)(F->macros[m].copied | (made ? 1u : 0u));
""", """        if (front_macro_isolated(F, m) && front_tape_reserve(F, F->macros[m].cache_count))
        {
""")
open(sys.argv[2], 'w').write(s)
