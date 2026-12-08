#!/usr/bin/env python3
# Not for merge (#3449): counts the rows of the verifier's row check by the route that decides them, summed over the
# processes of a corpus in a shared mapping of the file BUSTER_VERIFY_CENSUS names.
# Usage: census_patch.py TREE (a tree that holds the change)
import sys
p = sys.argv[1] + '/src/buster/compiler/ir.c'
s = open(p).read()
helper = r'''
// CENSUS (#3449, not for merge).
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
enum { IR_CENSUS_FUNCTIONS, IR_CENSUS_ROWS, IR_CENSUS_PENDING, IR_CENSUS_VECTOR, IR_CENSUS_CALLS, IR_CENSUS_CALLS_EXACT, IR_CENSUS_LANES_EXACT, IR_CENSUS_LANES_UNCHECKED, IR_CENSUS_SWEEPS, IR_CENSUS_SWEEP_ROWS, IR_CENSUS_CHUNKS, IR_CENSUS_CHUNKS_WAITING, IR_CENSUS_BATCHES, IR_CENSUS_BATCHES_WAITING, IR_CENSUS_KINDS };
typedef uint64_t IrCensus[IR_CENSUS_KINDS];
static IrCensus ir_census_local;
static IrCensus* ir_census = &ir_census_local;
__attribute__((constructor)) static void ir_census_open(void)
{
    const char* path = getenv("BUSTER_VERIFY_CENSUS");
    if (path != NULL)
    {
        const int fd = open(path, O_RDWR | O_CREAT, 0644);
        if (fd >= 0)
        {
            if (ftruncate(fd, (off_t)sizeof(IrCensus)) == 0)
            {
                void* mapping = mmap(NULL, sizeof(IrCensus), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
                if (mapping != MAP_FAILED)
                {
                    ir_census = (IrCensus*)mapping;
                }
            }
            close(fd);
        }
    }
}
static void ir_census_add(uint32_t kind, uint64_t count)
{
    __atomic_fetch_add(&(*ir_census)[kind], count, __ATOMIC_RELAXED);
}
'''
def rep(old, new):
    global s
    assert s.count(old) == 1, (s.count(old), old)
    s = s.replace(old, new)
anchor = "// An opcode table's (BUSTER_IR_OP_TABLE bytes) entries of 16 opcodes, one vpermi2b of its two halves."
rep(anchor, helper + '\n' + anchor)
rep('''    bool failed = false;
    while (!failed && lanes != 0)
    {''', '''    bool failed = false;
    ir_census_add(IR_CENSUS_LANES_EXACT, (uint64_t)__builtin_popcount(lanes));
    ir_census_add(IR_CENSUS_LANES_UNCHECKED, (uint64_t)__builtin_popcount(lanes & ~checked));
    while (!failed && lanes != 0)
    {''')
rep('''    IrCheck check = ir_check(IR_OK, BUSTER_IR_NONE, 0);
    for (uint32_t i = first; check.error == IR_OK && i < end; i += 1)
    {
        check = ir_check_instruction(f, i, false);''', '''    IrCheck check = ir_check(IR_OK, BUSTER_IR_NONE, 0);
    ir_census_add(IR_CENSUS_SWEEPS, 1);
    ir_census_add(IR_CENSUS_SWEEP_ROWS, end - first);
    for (uint32_t i = first; check.error == IR_OK && i < end; i += 1)
    {
        check = ir_check_instruction(f, i, false);''')
rep('''        const __mmask16 decided = lifetime | parameter | casts;
''', '''        const __mmask16 decided = lifetime | parameter | casts;
        ir_census_add(IR_CENSUS_PENDING, (uint64_t)__builtin_popcount(pending));
        ir_census_add(IR_CENSUS_VECTOR, (uint64_t)__builtin_popcount(decided));
        ir_census_add(IR_CENSUS_CALLS, (uint64_t)__builtin_popcount(called));
        ir_census_add(IR_CENSUS_BATCHES_WAITING, 1);
''')
rep('''        if (!ir_call_proved(f, head, second, calls[k]))
        {
''', '''        if (!ir_call_proved(f, head, second, calls[k]))
        {
            ir_census_add(IR_CENSUS_CALLS_EXACT, 1);
''')
rep('''        bool suspect = bad_terms != 0;
        if (waiting_count != 0)
        {''', '''        bool suspect = bad_terms != 0;
        ir_census_add(IR_CENSUS_CHUNKS, 1);
        ir_census_add(IR_CENSUS_BATCHES, batches);
        ir_census_add(IR_CENSUS_CHUNKS_WAITING, waiting_count != 0);
        if (waiting_count != 0)
        {''')
rep('''    if (check.error == IR_OK)
    {
        check.instruction = BUSTER_IR_NONE;
    }
    return check;
}

// A terminator's successor source by operation''', '''    ir_census_add(IR_CENSUS_FUNCTIONS, 1);
    ir_census_add(IR_CENSUS_ROWS, f->instruction_count);
    if (check.error == IR_OK)
    {
        check.instruction = BUSTER_IR_NONE;
    }
    return check;
}

// A terminator's successor source by operation''')
open(p, 'w').write(s)
