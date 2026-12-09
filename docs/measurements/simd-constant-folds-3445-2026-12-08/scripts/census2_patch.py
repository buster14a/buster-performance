#!/usr/bin/env python3
# Not for merge (#3445): counts the scalar floating fold's calls (ir_optimize_float_binary, #2720, which takes
# ir_optimize_simd_float as a vector of one lane) by operation and width, and how many fold, summed over a corpus's
# processes in a shared mapping of the file BUSTER_FLOAT_FOLD_CENSUS names.
# Usage: census2_patch.py TREE
import sys
p = sys.argv[1] + '/src/buster/compiler/ir_optimize.c'
s = open(p).read()
helper = r'''
// CENSUS (#3445, not for merge).
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
// [fadd, fsub, fmul, fdiv, fcmp][f32, f64][calls, folded].
typedef struct { uint64_t folds[5][2][2]; } IrFloatCensus;
static IrFloatCensus ir_float_census_local;
static IrFloatCensus* ir_float_census = &ir_float_census_local;
__attribute__((constructor)) static void ir_float_census_open(void)
{
    const char* path = getenv("BUSTER_FLOAT_FOLD_CENSUS");
    if (path != NULL)
    {
        const int fd = open(path, O_RDWR | O_CREAT, 0644);
        if (fd >= 0)
        {
            if (ftruncate(fd, (off_t)sizeof(IrFloatCensus)) == 0)
            {
                void* mapping = mmap(NULL, sizeof(IrFloatCensus), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
                if (mapping != MAP_FAILED)
                {
                    ir_float_census = (IrFloatCensus*)mapping;
                }
            }
            close(fd);
        }
    }
}
'''
def rep(old, new):
    global s
    assert s.count(old) == 1, (s.count(old), old)
    s = s.replace(old, new)
anchor = "static bool ir_optimize_float_binary(uint32_t op, uint32_t width, uint32_t predicate, uint64_t a, uint64_t b, uint64_t* value)\n{"
rep(anchor, helper + '\n' + anchor + '''
    const uint32_t census_op = op == IR_FADD ? 0 : op == IR_FSUB ? 1 : op == IR_FMUL ? 2 : op == IR_FDIV ? 3 : 4;
    __atomic_fetch_add(&ir_float_census->folds[census_op][width == 64][0], 1, __ATOMIC_RELAXED);''')
rep('''        *value = op == IR_FCMP ? output.words[0] & 1 : output.words[0];
        result = op == IR_FCMP || (*value & magnitude) <= exponent;
    }''', '''        *value = op == IR_FCMP ? output.words[0] & 1 : output.words[0];
        result = op == IR_FCMP || (*value & magnitude) <= exponent;
    }
    __atomic_fetch_add(&ir_float_census->folds[census_op][width == 64][1], result, __ATOMIC_RELAXED);''')
open(p, 'w').write(s)
