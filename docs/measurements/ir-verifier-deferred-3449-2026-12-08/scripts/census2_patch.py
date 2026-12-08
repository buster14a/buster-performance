#!/usr/bin/env python3
# Not for merge (#4317): after census_patch.py, also counts the rows that ir_check_lanes gives the exact check by
# opcode, apart for rows whose columns the batch proved and refused, and writes the opcodes' names beside the file.
# Usage: census2_patch.py TREE (a tree that holds the change and census_patch.py's)
import sys
p = sys.argv[1] + '/src/buster/compiler/ir.c'
s = open(p).read()
def rep(old, new):
    global s
    assert s.count(old) == 1, (s.count(old), old)
    s = s.replace(old, new)
rep('typedef uint64_t IrCensus[IR_CENSUS_KINDS];', 'typedef uint64_t IrCensus[IR_CENSUS_KINDS + 2 * 256];')
rep('''                    ir_census = (IrCensus*)mapping;
''', '''                    ir_census = (IrCensus*)mapping;
                    char names[4096];
                    snprintf(names, sizeof(names), "%s.names", path);
                    FILE* file = fopen(names, "w");
                    if (file != NULL)
                    {
                        for (uint32_t op = 0; op < IR_OP_COUNT; op += 1)
                        {
                            fprintf(file, "%u %s\\n", op, ir_op_names[op]);
                        }
                        fclose(file);
                    }
''')
rep('''        failed = ir_check_instruction(f, first + lane, ((checked >> lane) & 1) != 0).error != IR_OK;
''', '''        ir_census_add(IR_CENSUS_KINDS + 2u * f->op[first + lane] + ((checked >> lane) & 1u), 1);
        failed = ir_check_instruction(f, first + lane, ((checked >> lane) & 1) != 0).error != IR_OK;
''')
open(p, 'w').write(s)
