// The forms' hash (FNV-1a, 64 bits) over the text and its relocations, in a PIC object and in one without, with symbols
// of each kind lea_sym tells apart: undefined, defined with default visibility, hidden, local, a section's, weak.
static uint64_t c_direct_test_emit_hash(void)
{
    uint64_t hash = UINT64_C(0xcbf29ce484222325);
    FastArena arena;
    const bool made = fast_arena_init(&arena, UINT64_C(32) * 1024u * 1024u, true);
    bool ok = made;
    for (uint32_t pic = 0; pic < 2u && ok; pic += 1)
    {
        FastObj* obj = (FastObj*)fast_arena_alloc(&arena, sizeof(FastObj), 64);
        ok = obj != NULL && fast_obj_init(obj, &arena, pic != 0, true);
        if (ok)
        {
            uint32_t syms[6];
            syms[0] = fast_obj_add_sym(obj, "undefined", 9, STB_GLOBAL, STT_FUNC);
            syms[1] = fast_obj_add_sym(obj, "exported", 8, STB_GLOBAL, STT_OBJECT);
            obj->syms[syms[1]].section = FSEC_DATA;
            syms[2] = fast_obj_add_sym(obj, "hidden", 6, STB_GLOBAL, STT_OBJECT);
            obj->syms[syms[2]].section = FSEC_DATA;
            obj->syms[syms[2]].visibility = STV_HIDDEN;
            syms[3] = fast_obj_add_sym(obj, "local", 5, STB_LOCAL, STT_OBJECT);
            obj->syms[syms[3]].section = FSEC_BSS;
            syms[4] = obj->sec_sym_rodata;
            syms[5] = fast_obj_add_sym(obj, "weak", 4, STB_WEAK, STT_FUNC);
            c_direct_test_emit_forms(obj, syms, 6u);
            ok = !obj->overflow;
            const uint8_t* text = obj->text.data;
            const uint32_t length = BUSTER_TEST_TEXT_LENGTH(obj);
            for (uint32_t i = 0; i < length; i += 1)
            {
                hash = (hash ^ text[i]) * UINT64_C(0x100000001b3);
            }
            const uint8_t* relocations = (const uint8_t*)obj->rela_text.data;
            const uint64_t relocation_bytes = (uint64_t)obj->rela_text.count * sizeof(Elf64_Rela);
            for (uint64_t i = 0; i < relocation_bytes; i += 1)
            {
                hash = (hash ^ relocations[i]) * UINT64_C(0x100000001b3);
            }
            hash = (hash ^ length) * UINT64_C(0x100000001b3);
        }
    }
    if (made)
    {
        fast_arena_destroy(&arena);
    }
    return ok ? hash : 0u;
}
