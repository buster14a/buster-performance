# Each mutant: (name, old text, new text) on src/buster/compiler/ir_optimize_memory.c
mutants = [
    ("overlap-never", "                            m->key_overlapped[other] |= meet ? 1u : 0u;\n                            m->key_overlapped[keys] |= meet ? 1u : 0u;",
                      "                            m->key_overlapped[other] |= 0u;\n                            m->key_overlapped[keys] |= meet ? 0u : 0u;"),
    ("escape-never", "                        m->slot_private[slot] = 0;\n", "                        (void)0;\n"),
    ("writes-uncounted", "                const bool counted = (flags & (BUSTER_IR_MEMORY_EVENT_STORE | BUSTER_IR_MEMORY_EVENT_WRITE)) != 0;",
                         "                const bool counted = (flags & (BUSTER_IR_MEMORY_EVENT_STORE)) != 0;"),
    ("narrow-off", "                if (!taken && (flags & BUSTER_IR_MEMORY_EVENT_NARROW) != 0)", "                if (false && !taken && (flags & BUSTER_IR_MEMORY_EVENT_NARROW) != 0)"),
    ("stored-raw", "                uint32_t value = taken ? entry.value : through != BUSTER_IR_NONE ? through : r.value;",
                   "                uint32_t value = taken ? entry.value : (through != BUSTER_IR_NONE && false) ? through : r.value;"),
    ("family-unchecked", "                const bool clean = key_overlapped[r.key] != 0 ? writes == 0 : writes == family_counts[r.family] - entry.family_count;",
                         "                const bool clean = key_overlapped[r.key] != 0 ? writes == 0 : true;"),
    ("volatile-plain", "                if (slot == BUSTER_IR_NONE || m->slot_volatile[slot] == 0)", "                if (true)"),
]
