# gate_patch.py FILE: adds the #3450 gate's timing to typed_stream.c (not for merge): one line per function the vector
# path validates, appended to the file BUSTER_GATE names: its entries, locals, parameters, calls and arguments, whether
# its tables are plain (no aggregates' columns, no incoming variadic area, no aggregate or memory result), the TSC
# ticks of the tables' checks (tier0_scan_tables) and of the whole vector path (tier0_validate_accepts), and whether the
# vector path took it. The same patch applies to the base and to the head.
import sys
p = sys.argv[1]
s = open(p).read()
def rep(a, b):
    global s
    assert s.count(a) == 1, (s.count(a), a[:70])
    s = s.replace(a, b)
rep('''    if (!tier0_validate_accepts(function))
    {
        check = tier0_validate_scalar_entries(function);
    }
    return check;
}
''', '''    const uint64_t gate_start = __rdtsc();
    const bool gate_accepted = tier0_validate_accepts(function);
    const uint64_t gate_ticks = __rdtsc() - gate_start;
    if (!gate_accepted)
    {
        check = tier0_validate_scalar_entries(function);
    }
    typed_gate_line(function, gate_ticks, gate_accepted);
    return check;
}
''')
rep('''    valid = valid && tier0_scan_tables(function, call_tables, few_operands ? 0 : call_words, call_bases);
''', '''    const uint64_t gate_tables_start = __rdtsc();
    valid = valid && tier0_scan_tables(function, call_tables, few_operands ? 0 : call_words, call_bases);
    typed_gate_tables = __rdtsc() - gate_tables_start;
''')
rep('''// A block's first pass (tier0_validate_accepts), which its second reads: what needs nothing of the blocks before it.
''', r'''// GATE (#3450, not for merge).
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
static int typed_gate_fd = -2;
static uint64_t typed_gate_tables;
static __attribute__((noinline)) void typed_gate_line(const Tier0Function* function, uint64_t ticks, bool accepted)
{
    if (typed_gate_fd == -2)
    {
        const char* path = getenv("BUSTER_GATE");
        typed_gate_fd = path != NULL ? open(path, O_WRONLY | O_CREAT | O_APPEND, 0644) : -1;
    }
    if (typed_gate_fd >= 0)
    {
        const bool plain = function->argument_sizes == 0 && function->call_result_objects == 0 && function->incoming_variadic == 0 && function->result_size == 0 &&
                           function->result.kind != BUSTER_ABI_RESULT_MEMORY && function->vector_constant_count == 0 && function->operation_count == 0;
        char line[160];
        const int length = snprintf(line, sizeof(line), "G %u %u %u %u %u %d %llu %llu %d\n", function->count, function->local_count, function->parameter_count, function->call_count,
                                    function->argument_count, plain ? 1 : 0, (unsigned long long)typed_gate_tables, (unsigned long long)ticks, accepted ? 1 : 0);
        if (length > 0 && write(typed_gate_fd, line, (size_t)length) < 0)
        {
            typed_gate_fd = -1;
        }
    }
    typed_gate_tables = 0;
}

// A block's first pass (tier0_validate_accepts), which its second reads: what needs nothing of the blocks before it.
''')
open(p, 'w').write(s)
