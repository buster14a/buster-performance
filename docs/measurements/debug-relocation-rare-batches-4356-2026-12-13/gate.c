// GATE (#4356, not for merge): foreign_debug_check_vector's ticks a call (the least of 15 runs, rdtsc) on sections of
// `n` relocations made of the kernels' fixture's .rela.debug_info entries (gcc -g -O2) in turn, 16 bytes apart, the object's sections
// of strings merged as a link merges them (so that its first batch has references into .debug_str and .debug_line_str,
// two sections of merged strings), by pattern: 0 as they are; 1 an R_X86_64_NONE first; 2 one last; 3 the last field
// before the others; 4 an R_X86_64_NONE in every batch; 5 a field out of order in every batch; 6 an R_X86_64_PC32
// (refused) first; 7 one last; 8 the last one's symbol past the table; 9 an R_X86_64_NONE without a symbol first;
// 10 as they are from the fixture's ninth entry on (no batch with references into two sections of strings).
static void foreign_debug_gate(const char* directory, Arena* arena)
{
    ForeignTestPath path;
    ForeignTestPath object;
    for (uint32_t s = 0; s < BUSTER_ARRAY_LENGTH(foreign_debug_test_sources); s += 1)
    {
        snprintf(path, sizeof(path), "%s/%s", directory, foreign_debug_test_sources[s].name);
        foreign_test_write(path, foreign_debug_test_sources[s].text, strlen(foreign_debug_test_sources[s].text));
    }
    snprintf(path, sizeof(path), "%s/%s", directory, foreign_debug_test_sources[1].name);
    snprintf(object, sizeof(object), "%s/gate.o", directory);
    char include[BUSTER_FOREIGN_TEST_PATH_BYTES + 2];
    snprintf(include, sizeof(include), "-I%s", directory);
    char* arguments[] = { (char*)"gcc", (char*)"-c", (char*)"-g", (char*)"-O2", (char*)"-gz=none", include, path, (char*)"-o", object, 0 };
    const bool compiled = object_test_run(arguments, "/dev/null", "/dev/null") == 0;
    const String8 bytes = compiled ? foreign_test_read(arena, object) : (String8){ 0 };
    ImportElf elf = { 0 };
    ImportSymbols symbols = { 0 };
    bool read = bytes.pointer != 0 && import_elf(&elf, bytes, ET_REL).error == IMPORT_ERROR_NONE && import_symbols(&elf, &symbols).error == IMPORT_ERROR_NONE;
    ForeignObject input = { .elf = elf, .symbols = symbols };
    uint32_t relocation = 0;
    uint64_t most = 0;
    for (uint32_t section = 1; read && section < elf.section_count; section += 1)
    {
        const Elf64_Shdr header = import_section_header(&elf, section);
        uint32_t kind = 0;
        const bool debug = header.sh_type == SHT_RELA && header.sh_info < elf.section_count && foreign_debug_section(&input, header.sh_info, &kind);
        if (debug && header.sh_size / sizeof(Elf64_Rela) > most)
        {
            most = header.sh_size / sizeof(Elf64_Rela);
            relocation = section;
        }
    }
    static uint64_t bases[256];
    static SymbolId map[4096];
    static uint64_t meanings[4096];
    static uint32_t strings[256];
    static ForeignDebugStringSection string_sections[8];
    static uint64_t string_costs[8];
    static uint8_t string_storage[1u << 21];
    Arena string_arena = { .base = string_storage, .capacity = sizeof(string_storage) };
    uint32_t string_count = 0;
    read = read && relocation != 0 && elf.section_count <= BUSTER_ARRAY_LENGTH(bases) && symbols.count <= BUSTER_ARRAY_LENGTH(map);
    // The bases, the merged strings and the symbols' meanings, as foreign_debug_test_twins makes them: the copies below
    // differ from the object only in where their relocations are.
    for (uint32_t section = 0; read && section < elf.section_count; section += 1)
    {
        uint32_t other = 0;
        bases[section] = foreign_debug_section(&input, section, &other) ? 0x1000ull * section + 0x30 : UINT64_MAX;
        const Elf64_Shdr candidate = import_section_header(&elf, section);
        strings[section] = BUSTER_FOREIGN_DEBUG_STRINGS_NONE;
        if (section != 0 && bases[section] != UINT64_MAX && candidate.sh_size != 0 && string_count < BUSTER_ARRAY_LENGTH(string_sections) &&
            foreign_debug_strings_mergeable(&candidate, candidate.sh_addralign > 1 ? candidate.sh_addralign : 1))
        {
            ForeignDebugStringSection* merged = &string_sections[string_count];
            *merged = (ForeignDebugStringSection){ .section = section, .bytes = (const uint8_t*)bytes.pointer + candidate.sh_offset, .size = candidate.sh_size };
            merged->index = BUSTER_ARENA_PUSH_ARRAY(&string_arena, uint32_t, (candidate.sh_size + BUSTER_EXECUTABLE_DEBUG_STRING_BUCKET - 1) / BUSTER_EXECUTABLE_DEBUG_STRING_BUCKET + 1);
            read = merged->index != 0;
            string_costs[string_count] = (string_count != 0 ? string_costs[string_count - 1] : 0) + candidate.sh_size;
            strings[section] = string_count;
            string_count += 1;
        }
    }
    if (read && string_count != 0)
    {
        ForeignDebugStringPool pool = { .sections = string_sections, .count = string_count, .costs = string_costs, .base = 0x2000, .limit = UINT32_MAX, .arena = &string_arena };
        foreign_debug_strings_merge(&pool);
        read = pool.result.error == FOREIGN_LINK_ERROR_NONE;
    }
    for (uint32_t index = 0; read && index < symbols.count; index += 1)
    {
        map[index] = index % 3 == 0 ? 0 : index + 100;
    }
    const ImportObject imported = { .symbols = map, .symbol_count = symbols.count };
    if (read)
    {
        foreign_debug_resolve(&input, &imported, bases, strings, meanings);
    }
    printf("gate: %s, %llu relocations in section %u, %u symbols, %u sections of strings merged\n", read ? "read" : "FAILED", (unsigned long long)most, relocation, symbols.count,
           string_count);
    static const uint32_t sizes[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 24, 31, 32, 33, 64, 128, 256, 1024, 4096 };
    const uint64_t capacity = 4096;
    const uint64_t place = (bytes.length + 7) & ~7ull;
    Elf64_Rela* entries = read ? BUSTER_ARENA_PUSH_ARRAY(arena, Elf64_Rela, capacity) : 0;
    uint8_t* copy = read ? arena_push(arena, place + capacity * sizeof(Elf64_Rela), 64) : 0;
    const Elf64_Shdr header = read ? import_section_header(&elf, relocation) : (Elf64_Shdr){ 0 };
    uint64_t sink = 0;
    for (uint32_t z = 0; entries != 0 && copy != 0 && z < BUSTER_ARRAY_LENGTH(sizes); z += 1)
    {
        const uint64_t n = sizes[z];
        for (uint32_t pattern = 0; pattern < 11; pattern += 1)
        {
            for (uint64_t r = 0; r < n; r += 1)
            {
                const uint64_t entry = pattern == 10 ? 8 + r % (most - 8) : r % most;
                memcpy(&entries[r], bytes.pointer + header.sh_offset + entry * sizeof(Elf64_Rela), sizeof(Elf64_Rela));
                entries[r].r_offset = 16 * (r + 1);
                const uint32_t index = (uint32_t)ELF64_R_SYM(entries[r].r_info);
                const uint32_t type = ELF64_R_TYPE(entries[r].r_info);
                const bool first = r == 0;
                const bool last = r + 1 == n;
                if ((pattern == 1 && first) || (pattern == 2 && last) || (pattern == 4 && r % 8 == 3))
                {
                    entries[r].r_info = ELF64_R_INFO(index, R_X86_64_NONE);
                }
                if (pattern == 9 && first)
                {
                    entries[r].r_info = ELF64_R_INFO(0, R_X86_64_NONE);
                }
                if ((pattern == 3 && last && n > 1) || (pattern == 5 && r % 8 == 4))
                {
                    entries[r].r_offset = pattern == 3 ? 0 : 16 * (r - 1) + 8;
                }
                if ((pattern == 6 && first) || (pattern == 7 && last))
                {
                    entries[r].r_info = ELF64_R_INFO(index, R_X86_64_PC32);
                }
                if (pattern == 8 && last)
                {
                    entries[r].r_info = ELF64_R_INFO(symbols.count, type);
                }
            }
            memcpy(copy, bytes.pointer, bytes.length);
            memset(copy + bytes.length, 0, place - bytes.length);
            memcpy(copy + place, entries, n * sizeof(Elf64_Rela));
            Elf64_Shdr moved = header;
            moved.sh_offset = place;
            moved.sh_size = n * sizeof(Elf64_Rela);
            memcpy(copy + elf.section_offset + (uint64_t)relocation * sizeof(Elf64_Shdr), &moved, sizeof(moved));
            ImportElf copied = { 0 };
            ImportSymbols copied_symbols = { 0 };
            const bool valid = import_elf(&copied, (String8){ .pointer = (char*)copy, .length = place + n * sizeof(Elf64_Rela) }, ET_REL).error == IMPORT_ERROR_NONE &&
                               import_symbols(&copied, &copied_symbols).error == IMPORT_ERROR_NONE;
            const ForeignObject changed = { .elf = copied, .symbols = copied_symbols };
            const ForeignDebugSection section = {
                .input = &changed,
                .relocation_section = relocation,
                .size = 16 * (n + 2),
                .bases = bases,
                .meanings = meanings,
                .strings = strings,
                .string_sections = string_sections,
            };
            const uint64_t calls = 40000 / n + 1;
            uint64_t best = UINT64_MAX;
            ForeignLinkResult result = { 0 };
            ForeignDebugChecked checked = { 0 };
            for (uint32_t run = 0; valid && run < 15; run += 1)
            {
                const uint64_t start = __rdtsc();
                for (uint64_t call = 0; call < calls; call += 1)
                {
                    checked = (ForeignDebugChecked){ .first_offset = UINT64_MAX };
                    result = foreign_debug_check_vector(&section, &checked);
                    sink += result.error + checked.end;
                    __asm__ volatile("" : : "r"(&section) : "memory");
                }
                const uint64_t ticks = __rdtsc() - start;
                best = ticks < best ? ticks : best;
            }
            printf("gate\t%llu\t%u\t%.2f\t%u\t%u\t%llu\t%u\t%llu\n", (unsigned long long)n, pattern, valid ? (double)best / (double)calls : -1.0, (uint32_t)result.error,
                   result.import.relocation, (unsigned long long)checked.end, (uint32_t)checked.skips, (unsigned long long)checked.first_offset);
        }
    }
    printf("gate: sink %llu\n", (unsigned long long)sink);
    fflush(stdout);
    exit(0);
}

