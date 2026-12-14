#!/usr/bin/env python3
# Not for merge (#3445): counts ir_optimize_simd_fold's calls and folds by the fold's kind and lane width, and the
# instructions ir_optimize_simd_transfer visits, summed over a corpus's processes in a shared mapping of the file
# BUSTER_SIMD_FOLD_CENSUS names.
# Usage: census_patch.py TREE
import sys
p = sys.argv[1] + '/src/buster/compiler/ir_optimize_simd.c'
s = open(p).read()
helper = r'''
// CENSUS (#3445, not for merge).
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
enum { IR_SIMD_CENSUS_FLOAT, IR_SIMD_CENSUS_FLOAT_COMPARE, IR_SIMD_CENSUS_FMA, IR_SIMD_CENSUS_CONVERSION, IR_SIMD_CENSUS_BITWISE, IR_SIMD_CENSUS_SELECT, IR_SIMD_CENSUS_SHIFT, IR_SIMD_CENSUS_INTEGER, IR_SIMD_CENSUS_INTEGER_COMPARE, IR_SIMD_CENSUS_CLASSES };
// [class][width: 8, 16, 32, 64][calls, folded, lanes]; then the transfers and the functions with vector storage.
typedef struct { uint64_t folds[IR_SIMD_CENSUS_CLASSES][4][3]; uint64_t transfers; uint64_t storages; } IrSimdCensus;
static IrSimdCensus ir_simd_census_local;
static IrSimdCensus* ir_simd_census = &ir_simd_census_local;
__attribute__((constructor)) static void ir_simd_census_open(void)
{
    const char* path = getenv("BUSTER_SIMD_FOLD_CENSUS");
    if (path != NULL)
    {
        const int fd = open(path, O_RDWR | O_CREAT, 0644);
        if (fd >= 0)
        {
            if (ftruncate(fd, (off_t)sizeof(IrSimdCensus)) == 0)
            {
                void* mapping = mmap(NULL, sizeof(IrSimdCensus), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
                if (mapping != MAP_FAILED)
                {
                    ir_simd_census = (IrSimdCensus*)mapping;
                }
            }
            close(fd);
        }
    }
}
static void ir_simd_census_add(uint64_t* counter, uint64_t count)
{
    __atomic_fetch_add(counter, count, __ATOMIC_RELAXED);
}
'''
def rep(old, new):
    global s
    assert s.count(old) == 1, (s.count(old), old)
    s = s.replace(old, new)
anchor = "static bool ir_optimize_simd_effect(const IrFunction* f, uint32_t i)\n{"
rep(anchor, helper + '\n' + anchor)
rep('''        bool ok = true;
        work->vector_indices = ir_allocate(work->scratch, count, sizeof(uint32_t), &ok);''', '''        bool ok = true;
        ir_simd_census_add(&ir_simd_census->storages, 1);
        work->vector_indices = ir_allocate(work->scratch, count, sizeof(uint32_t), &ok);''')
rep('''    uint8_t result = IROPT_OVERDEFINED;
    if (op == IR_VCONST)
    {''', '''    uint8_t result = IROPT_OVERDEFINED;
    ir_simd_census_add(&ir_simd_census->transfers, 1);
    if (op == IR_VCONST)
    {''')
rep('''    IrSimdValue staged = { 0 };
    bool folded = true;
    if (f->flags[i] >= IR_SIMD_LANE_F32 && (op == IR_VCMP''', '''    IrSimdValue staged = { 0 };
    bool folded = true;
    const bool census_float = f->flags[i] >= IR_SIMD_LANE_F32 && (op == IR_VCMP || op == IR_FADD || op == IR_FSUB || op == IR_FMUL || op == IR_FDIV);
    const uint32_t census_class = census_float ? (op == IR_VCMP ? IR_SIMD_CENSUS_FLOAT_COMPARE : IR_SIMD_CENSUS_FLOAT) : op == IR_FMA ? IR_SIMD_CENSUS_FMA : (op == IR_SITOFP || op == IR_UITOFP || op == IR_FPTOSI || op == IR_FPTOUI) ? IR_SIMD_CENSUS_CONVERSION : (op == IR_AND || op == IR_OR || op == IR_XOR || op == IR_NOT) ? IR_SIMD_CENSUS_BITWISE : op == IR_VSELECT ? IR_SIMD_CENSUS_SELECT : (op == IR_SHL || op == IR_LSHR || op == IR_ASHR) ? IR_SIMD_CENSUS_SHIFT : op == IR_VCMP ? IR_SIMD_CENSUS_INTEGER_COMPARE : IR_SIMD_CENSUS_INTEGER;
    const uint32_t census_width = width == 8 ? 0 : width == 16 ? 1 : width == 32 ? 2 : 3;
    ir_simd_census_add(&ir_simd_census->folds[census_class][census_width][0], 1);
    ir_simd_census_add(&ir_simd_census->folds[census_class][census_width][2], width != 0 ? bits / width : 0);
    if (f->flags[i] >= IR_SIMD_LANE_F32 && (op == IR_VCMP''')
rep('''    if (folded)
    {
        *output = staged;
    }
    return folded;
}

static uint8_t ir_optimize_simd_transfer(''', '''    if (folded)
    {
        ir_simd_census_add(&ir_simd_census->folds[census_class][census_width][1], 1);
        *output = staged;
    }
    return folded;
}

static uint8_t ir_optimize_simd_transfer(''')
open(p, 'w').write(s)
