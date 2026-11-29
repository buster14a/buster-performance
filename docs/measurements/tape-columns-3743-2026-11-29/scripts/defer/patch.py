# patch.py SRC: the defer emulation's hooks in a copy of the tape generator's sources (the marks' patch already in).
# Every edit is an exact replacement that must be found the number of times stated.
import sys
root = sys.argv[1] + '/buster/compiler/'
def edit(name, old, new, count=1):
    p = root + name
    s = open(p).read()
    n = s.count(old)
    if n != count: raise SystemExit('%s: %r found %d times, not %d' % (name, old[:60], n, count))
    open(p, 'w').write(s.replace(old, new))

# the early header, where the generator's first file starts and before the object's relocation functions
edit('c_tape_x86.c', '#include "col_trace_early.h"', '#include "col_trace_early.h"\n#include "col_defer_early.h"')
edit('c_tape_elf.c', 'static inline void tape_object_reloc(', '#include "col_defer_early.h"\nstatic inline void tape_object_reloc(')
edit('c_tape_elf.c', '''        compiled->relocs[section][count] = (TapeReloc){ .offset = (uint32_t)offset, .sym = sym, .addend = (int32_t)addend, .type = type };
''', '''        compiled->relocs[section][count] = (TapeReloc){ .offset = (uint32_t)offset, .sym = sym, .addend = (int32_t)addend, .type = type };
        COL_DEFER_RELOC(section, count);
''')
edit('c_tape_elf.c', '''        compiled->fixups[compiled->fixup_count] = (TapeReloc){ .offset = (uint32_t)offset, .sym = sym };
''', '''        compiled->fixups[compiled->fixup_count] = (TapeReloc){ .offset = (uint32_t)offset, .sym = sym };
        COL_DEFER_FIXUP(compiled->fixup_count);
''')

# the bindings' view: what a name's binding is read through (the bindings by identifier; in the second pass the
# snapshot by the token's index in it)
edit('c_tape_x86.c', '    TapeValue* bindings;       // by identifier\n', '    TapeValue* bindings;       // by identifier\n    const TapeValue* view;     // what a name is read through: bindings by view_data[token]\n    const uint32_t* view_data;\n')
edit('c_tape_cc.c', '    cc->bindings = (TapeValue*)tape_arena_span(arena, (uint64_t)BUSTER_TAPE_IDENT_SLOTS_MAX * sizeof(TapeValue));\n',
     '    cc->bindings = (TapeValue*)tape_arena_span(arena, (uint64_t)BUSTER_TAPE_IDENT_SLOTS_MAX * sizeof(TapeValue));\n    cc->view = cc->bindings;\n')
edit('c_tape_types.c', '    cc->data = tape->data;\n', '    cc->data = tape->data;\n    cc->view_data = cc->data;\n')
edit('c_tape_cc.c', '    cc->data = cc->replay_data + first;\n', '    cc->data = cc->replay_data + first;\n    cc->view_data = cc->data;\n')
edit('c_tape_cc.c', '    cc->data = data;\n    cc->pairs = pairs;\n', '    cc->data = data;\n    cc->view_data = data;\n    cc->pairs = pairs;\n')
edit('c_tape_types.c', 'const TapeValue* const binding = cc->bindings + cc->data[cc->pos];', 'const TapeValue* const binding = cc->view + cc->view_data[cc->pos];', 4)
edit('c_tape_types.c', '(kind == TAPE_IDENT && cc->bindings[data].kind == TAPE_VALUE_TYPEDEF);', '(kind == TAPE_IDENT && cc->view[data].kind == TAPE_VALUE_TYPEDEF);')
edit('c_tape_types.c', 'return tape_cc_starts_type(cc, kind, cc->data[cc->pos + ahead]);', 'return tape_cc_starts_type(cc, kind, cc->view_data[cc->pos + ahead]);')
edit('c_tape_types.c', 'tape_cc_starts_type(cc, next, cc->data[cc->pos + 1u])', 'tape_cc_starts_type(cc, next, cc->view_data[cc->pos + 1u])')
edit('c_tape_expr.c', 'if (tape_cc_starts_type(cc, next, cc->data[cc->pos]))', 'if (tape_cc_starts_type(cc, next, cc->view_data[cc->pos]))')
edit('c_tape_cc.c', 'else if (tape_cc_starts_type(cc, first, cc->data[cc->pos]) ||', 'else if (tape_cc_starts_type(cc, first, cc->view_data[cc->pos]) ||')
edit('c_tape_expr.c', 'static inline __attribute__((always_inline)) void tape_expr_push_ident(TapeCC* cc, uint32_t ident)', 'static inline __attribute__((always_inline)) void tape_expr_push_ident(TapeCC* cc, uint32_t ident, uint32_t pos)')
edit('c_tape_expr.c', '    const TapeValue* const binding = cc->bindings + ident;\n    const __m128i raw', '    const TapeValue* const binding = cc->view + cc->view_data[pos];\n    const __m128i raw')
edit('c_tape_expr.c', 'tape_expr_push_ident(cc, data[pos]);', 'tape_expr_push_ident(cc, data[pos], pos);', 12)

# jumps: every field's place and the holes before it; every patched field's target's holes
edit('c_tape_x86.c', '''    p[0] = 0xe9;
    memcpy(p + 1, &chain, 4);
    cc->cp = p + 5;
''', '''    p[0] = 0xe9;
    memcpy(p + 1, &chain, 4);
    cc->cp = p + 5;
    COL_DEFER_JUMP((uint32_t)(p + 1 - cc->text));
''')
edit('c_tape_x86.c', '''    memcpy(p + 2, &chain, 4);
    cc->cp = p + 6;
''', '''    memcpy(p + 2, &chain, 4);
    cc->cp = p + 6;
    COL_DEFER_JUMP((uint32_t)(p + 2 - cc->text));
''')
edit('c_tape_x86.c', '''        const int32_t rel = (int32_t)(target - (at + 4u));
        memcpy(text + at, &rel, 4);
''', '''        const int32_t rel = (int32_t)(target - (at + 4u));
        memcpy(text + at, &rel, 4);
        COL_DEFER_PATCH(at);
''')
edit('c_tape_x86.c', '''        cc->cp[0] = 0xeb;
        cc->cp[1] = (uint8_t)near;
        cc->cp += 2;
''', '''        cc->cp[0] = 0xeb;
        cc->cp[1] = (uint8_t)near;
        cc->cp += 2;
        COL_DEFER_BACK((uint32_t)(cc->cp - 1 - cc->text));
''')
edit('c_tape_x86.c', '''        cc->cp[0] = 0xe9;
        memcpy(cc->cp + 1, &rel, 4);
        cc->cp += 5;
''', '''        cc->cp[0] = 0xe9;
        memcpy(cc->cp + 1, &rel, 4);
        cc->cp += 5;
        COL_DEFER_BACK((uint32_t)(cc->cp - 4 - cc->text));
''')
edit('c_tape_x86.c', '''        cc->cp[0] = (uint8_t)(0x70u | condition);
        cc->cp[1] = (uint8_t)near;
        cc->cp += 2;
''', '''        cc->cp[0] = (uint8_t)(0x70u | condition);
        cc->cp[1] = (uint8_t)near;
        cc->cp += 2;
        COL_DEFER_BACK((uint32_t)(cc->cp - 1 - cc->text));
''')
edit('c_tape_x86.c', '''        memcpy(cc->cp + 2, &rel, 4);
        cc->cp += 6;
''', '''        memcpy(cc->cp + 2, &rel, 4);
        cc->cp += 6;
        COL_DEFER_BACK((uint32_t)(cc->cp - 4 - cc->text));
''')

# the statement loop: an expression statement or an if head set aside where the defer step takes it
edit('c_tape_cc.c', '''                if (shape == BUSTER_TAPE_SHAPE_VOID_CONSTANT && cc->kinds[cc->pos + 8u] == TAPE_SEMI)
                {
                    cc->pos += 9;
                }
                else
                {''', '''                if (shape == BUSTER_TAPE_SHAPE_VOID_CONSTANT && cc->kinds[cc->pos + 8u] == TAPE_SEMI)
                {
                    cc->pos += 9;
                }
                else if (col_defer_statement(cc))
                {
                }
                else
                {''')
edit('c_tape_cc.c', '''            case TAPE_KW_IF:
            {
                cc->pos += 1;
                const uint32_t chain = tape_cc_condition(cc);
                TapeControl* const control = tape_cc_control_push(cc, TAPE_CONTROL_IF);
                control->a = chain;
                break;
            }''', '''            case TAPE_KW_IF:
            {
                const uint32_t record = col_defer_if(cc);
                uint32_t chain = 0;
                if (record == 0)
                {
                    cc->pos += 1;
                    chain = tape_cc_condition(cc);
                }
                TapeControl* const control = tape_cc_control_push(cc, TAPE_CONTROL_IF);
                control->a = chain;
                control->b = record;
                break;
            }''')
edit('c_tape_cc.c', '''                else if (cc->bindings[cc->data[cc->pos]].kind == TAPE_VALUE_TYPEDEF)
                {
                    (void)tape_cc_declaration(cc);
                    ended = true;
                }
                else
                {''', '''                else if (cc->bindings[cc->data[cc->pos]].kind == TAPE_VALUE_TYPEDEF)
                {
                    (void)tape_cc_declaration(cc);
                    ended = true;
                }
                else if (col_defer_statement(cc))
                {
                    ended = true;
                }
                else
                {''')
edit('c_tape_cc.c', '''                if ((kind >= TAPE_KW_VOID && kind <= TAPE_KW_ALIGNAS) || kind == TAPE_KW_STATIC_ASSERT)
                {
                    (void)tape_cc_declaration(cc);
                }
                else
                {''', '''                if ((kind >= TAPE_KW_VOID && kind <= TAPE_KW_ALIGNAS) || kind == TAPE_KW_STATIC_ASSERT)
                {
                    (void)tape_cc_declaration(cc);
                }
                else if (col_defer_statement(cc))
                {
                }
                else
                {''')
# an if's end: where a set-aside head's false jumps go
edit('c_tape_cc.c', '''                    const uint32_t over = tape_cc_jump(cc, 0);
                    tape_cc_patch_chain(cc, control->a, tape_cc_here(cc));
                    control->kind = TAPE_CONTROL_ELSE;''', '''                    const uint32_t over = tape_cc_jump(cc, 0);
                    tape_cc_patch_chain(cc, control->a, tape_cc_here(cc));
                    COL_DEFER_LABEL(control->b, tape_cc_here(cc));
                    control->kind = TAPE_CONTROL_ELSE;''')
edit('c_tape_cc.c', '''                else
                {
                    tape_cc_patch_chain(cc, control->a, tape_cc_here(cc));
                    cc->control_count -= 1;
                }
                break;
            case TAPE_CONTROL_ELSE:''', '''                else
                {
                    tape_cc_patch_chain(cc, control->a, tape_cc_here(cc));
                    COL_DEFER_LABEL(control->b, tape_cc_here(cc));
                    cc->control_count -= 1;
                }
                break;
            case TAPE_CONTROL_ELSE:''')
# the function's end: its record, and the batch's flush where enough statements wait; the unit's end: the rest
edit('c_tape_cc.c', '''    memcpy(cc->text + cc->frame_patch, &frame, 4);
''', '''    memcpy(cc->text + cc->frame_patch, &frame, 4);
    col_defer_function_end(cc, sym, start);
''')
edit('c_tape_cc.c', '''        COL_MARK(cc, COL_MARK_UNIT_END);
''', '''        col_defer_unit_end(cc);
        COL_MARK(cc, COL_MARK_UNIT_END);
''')
edit('c_tape_cc.c', '''static void tape_cc_function(TapeCC* cc, uint32_t sym, uint32_t type, uint32_t name)
{''', '''#include "col_defer.c"

static void tape_cc_function(TapeCC* cc, uint32_t sym, uint32_t type, uint32_t name)
{''')
edit('c_tape_cc.c', '''        bool running = true;
        while (running && cc->bail == NULL)
        {
            COL_MARK(cc, COL_MARK_FILE);
''', '''        bool running = true;
        if (col_defer.mode != 0)
        {
            col_defer_setup(&col_defer, cc, arena);
        }
        while (running && cc->bail == NULL)
        {
            COL_MARK(cc, COL_MARK_FILE);
''')
print('patched')
