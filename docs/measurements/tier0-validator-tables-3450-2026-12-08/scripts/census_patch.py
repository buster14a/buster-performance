# census_patch.py FILE: adds the #3450 census to typed_stream.c (not for merge): one line per validated function,
# appended to the file BUSTER_CENSUS names.
import sys
p = sys.argv[1]
s = open(p).read()
old = '''    if (!tier0_validate_accepts(function))
    {
        check = tier0_validate_scalar_entries(function);
    }
    return check;
}
'''
new = '''    const bool census_accepted = tier0_validate_accepts(function);
    if (!census_accepted)
    {
        check = tier0_validate_scalar_entries(function);
    }
    typed_census_line(function, census_accepted, check.error == TIER0_OK);
    return check;
}
'''
assert s.count(old) == 1
s = s.replace(old, new)
helper = r'''
// CENSUS (#3450, not for merge): one line per validated function, appended to the file BUSTER_CENSUS names.
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
static int typed_census_fd = -2;
static int typed_census_segments;
static void typed_census_line(const Tier0Function* function, bool accepted, bool valid)
{
    if (typed_census_fd == -2)
    {
        const char* path = getenv("BUSTER_CENSUS");
        typed_census_fd = path != NULL ? open(path, O_WRONLY | O_CREAT | O_APPEND, 0644) : -1;
    }
    if (typed_census_fd >= 0)
    {
        uint32_t first_kind = 0;
        uint32_t first_class = 0;
        uint32_t x86 = 0;
        uint32_t tails = 0;
        uint32_t vector_classes = 0;
        uint32_t mask_classes = 0;
        uint32_t most_operands = 0;
        for (uint32_t i = 0; i < function->count; i += 1)
        {
            const uint32_t kind = function->kinds[i];
            const uint32_t class = function->classes[i];
            const bool odd = kind == 0 || kind >= BUSTER_TYPED_TAIL_CALL || class >= BUSTER_TYPED_CLASS_VECTOR;
            if (odd && first_kind == 0 && first_class == 0)
            {
                first_kind = kind;
                first_class = class;
            }
            x86 += kind == BUSTER_TYPED_X86;
            tails += kind == BUSTER_TYPED_TAIL_CALL;
            vector_classes += class == BUSTER_TYPED_CLASS_VECTOR;
            mask_classes += class > BUSTER_TYPED_CLASS_VECTOR;
        }
        uint32_t aggregates = 0;
        uint32_t objects = 0;
        uint32_t result_objects = 0;
        uint32_t asm_bodies = 0;
        for (uint32_t c = 0; c < function->call_count; c += 1)
        {
            const uint32_t operands = function->call_argument_counts[c] + (function->call_targets[c] == 0);
            most_operands = operands > most_operands ? operands : most_operands;
            result_objects += function->call_result_objects != 0 && function->call_result_objects[c] != 0;
            asm_bodies += function->call_asm != 0 && function->call_asm[c] != 0;
        }
        for (uint32_t a = 0; a < function->argument_count && function->argument_sizes != 0; a += 1)
        {
            aggregates += function->argument_sizes[a] != 0;
        }
        for (uint32_t l = 0; l < function->local_count && function->local_sizes != 0; l += 1)
        {
            objects += function->local_sizes[l] != 0;
        }
        char line[640];
        const int length = snprintf(line, sizeof(line), "F accepted %u valid %u segments %u count %u locals %u parameters %u calls %u arguments %u vectors %u masks %u tails %u sizes %u result_objects %u incoming %u result_size %u memory %u vconst %u operations %u first_kind %u first_class %u x86 %u tail_entries %u vclass %u mclass %u most_operands %u aggregates %u objects %u result_object_calls %u asm %u x87 %u\n",
                                    accepted, valid, typed_census_segments, function->count, function->local_count, function->parameter_count, function->call_count, function->argument_count,
                                    function->vectors, function->masks, function->call_tails != 0, function->argument_sizes != 0, function->call_result_objects != 0, function->incoming_variadic != 0,
                                    function->result_size, function->result.kind == BUSTER_ABI_RESULT_MEMORY, function->vector_constant_count, function->operation_count, first_kind, first_class,
                                    x86, tails, vector_classes, mask_classes, most_operands, aggregates, objects, result_objects, asm_bodies, function->x87);
        if (length > 0 && write(typed_census_fd, line, (size_t)length) < 0)
        {
            typed_census_fd = -1;
        }
        // The aggregates' shapes: each aggregate argument (A), each parameter of a function with objects or an incoming
        // area (P), each call into an object (R) and the function's own aggregate result (X).
        for (uint32_t c = 0; c < function->call_count && typed_census_fd >= 0; c += 1)
        {
            for (uint32_t a = 0; a < function->call_argument_counts[c] && function->argument_sizes != 0; a += 1)
            {
                const uint32_t argument = function->call_first[c] + a;
                if (argument < function->argument_count && function->argument_sizes[argument] != 0)
                {
                    const AbiLocation location = function->argument_locations[argument];
                    const int n = snprintf(line, sizeof(line), "A kind %u flags %u reg0 %u reg1 %u size %u offset %u class %u body %u\n", location.kind, abi_location_flags(location), location.registers[0],
                                           location.registers[1], function->argument_sizes[argument], location.stack_offset, function->argument_classes[argument],
                                           function->call_asm != 0 && function->call_asm[c] != 0);
                    if (n > 0 && write(typed_census_fd, line, (size_t)n) < 0)
                    {
                        typed_census_fd = -1;
                    }
                }
            }
            if (function->call_result_objects != 0 && function->call_result_objects[c] != 0)
            {
                const AbiReturn result = function->calls[c].result;
                const uint32_t object = function->call_result_objects[c];
                const int n = snprintf(line, sizeof(line), "R kind %u flags %u part %u reg0 %u reg1 %u reg2 %u reg3 %u hidden %u size %u pop %u\n", result.kind, result.flags, result.part_bytes, result.registers[0],
                                       result.registers[1], result.registers[2], result.registers[3], object == BUSTER_TIER0_RESULT_HIDDEN,
                                       object != BUSTER_TIER0_RESULT_HIDDEN && object - 1 < function->local_count && function->local_sizes != 0 ? function->local_sizes[object - 1] : 0,
                                       result.callee_pop_slots);
                if (n > 0 && write(typed_census_fd, line, (size_t)n) < 0)
                {
                    typed_census_fd = -1;
                }
            }
        }
        for (uint32_t p = 0; p < function->parameter_count && typed_census_fd >= 0 && (function->local_sizes != 0 || function->incoming_variadic != 0); p += 1)
        {
            const AbiLocation location = function->parameters[p];
            const int n = snprintf(line, sizeof(line), "P kind %u flags %u reg0 %u reg1 %u size %u offset %u class %u incoming %u\n", location.kind, abi_location_flags(location), location.registers[0],
                                   location.registers[1], function->local_sizes != 0 ? function->local_sizes[p] : 0, location.stack_offset, function->local_classes[p], function->incoming_variadic != 0);
            if (n > 0 && write(typed_census_fd, line, (size_t)n) < 0)
            {
                typed_census_fd = -1;
            }
        }
        if ((function->result_size != 0 || function->result.kind == BUSTER_ABI_RESULT_MEMORY) && typed_census_fd >= 0)
        {
            const AbiReturn result = function->result;
            const int n = snprintf(line, sizeof(line), "X kind %u flags %u part %u reg0 %u reg1 %u reg2 %u reg3 %u size %u pop %u\n", result.kind, result.flags, result.part_bytes, result.registers[0],
                                   result.registers[1], result.registers[2], result.registers[3], function->result_size, result.callee_pop_slots);
            if (n > 0 && write(typed_census_fd, line, (size_t)n) < 0)
            {
                typed_census_fd = -1;
            }
        }
        if (function->incoming_variadic != 0 && typed_census_fd >= 0)
        {
            const AbiCall* incoming = function->incoming_variadic;
            uint32_t roles = 0;
            for (uint32_t l = 0; l < function->local_count; l += 1)
            {
                roles |= function->local_flags[l] & BUSTER_TYPED_LOCAL_ADDRESS_ONLY;
            }
            const int n = snprintf(line, sizeof(line), "V integer %u vector %u alignment %u bytes %u roles %u\n", incoming->integer_registers, incoming->vector_registers, incoming->stack_alignment_log2,
                                   incoming->stack_bytes, roles);
            if (n > 0 && write(typed_census_fd, line, (size_t)n) < 0)
            {
                typed_census_fd = -1;
            }
        }
    }
}
'''
anchor = "// tier0_validate's body, for a function without segment overrides: the vector path, and the scalar validator for the\n"
assert s.count(anchor) == 1
s = s.replace(anchor, helper + anchor)
old2 = "        check = vector ? tier0_validate_entries(&stripped) : tier0_validate_scalar_entries(&stripped);\n"
assert s.count(old2) == 1
s = s.replace(old2, "        typed_census_segments = 1;\n" + old2 + "        typed_census_segments = 0;\n")
open(p, 'w').write(s)
