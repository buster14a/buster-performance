#!/usr/bin/env python3
# Not for merge (#3449): wraps the verifier's row and dominance checks with TSC reads, summed per bin of the function's
# instruction count, and appends the sums to the file BUSTER_VERIFY_TICKS names when the process exits.
# Usage: ticks_patch.py TREE
import sys
p = sys.argv[1] + '/src/buster/compiler/ir.c'
s = open(p).read()
helper = r'''
// TICKS (#3449, not for merge). The counters live in a shared mapping of the file BUSTER_VERIFY_TICKS names, so that they
// outlive a process that leaves without running its exit handlers, and add up over the processes of a corpus.
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <x86intrin.h>
enum { IR_TICKS_ROWS, IR_TICKS_DOMINANCE, IR_TICKS_ORDERED, IR_TICKS_KINDS };
typedef uint64_t IrTicks[IR_TICKS_KINDS][6][3];
static IrTicks ir_ticks_local;
static IrTicks* ir_ticks = &ir_ticks_local;
__attribute__((constructor)) static void ir_ticks_open(void)
{
    const char* path = getenv("BUSTER_VERIFY_TICKS");
    if (path != NULL)
    {
        const int fd = open(path, O_RDWR | O_CREAT, 0644);
        if (fd >= 0)
        {
            if (ftruncate(fd, (off_t)sizeof(IrTicks)) == 0)
            {
                void* mapping = mmap(NULL, sizeof(IrTicks), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
                if (mapping != MAP_FAILED)
                {
                    ir_ticks = (IrTicks*)mapping;
                }
            }
            close(fd);
        }
    }
}
static void ir_ticks_add(uint32_t kind, uint32_t rows, uint64_t ticks)
{
    const uint32_t bin = rows < 32 ? 0 : rows < 128 ? 1 : rows < 512 ? 2 : rows < 2048 ? 3 : rows < 8192 ? 4 : 5;
    __atomic_fetch_add(&(*ir_ticks)[kind][bin][0], 1, __ATOMIC_RELAXED);
    __atomic_fetch_add(&(*ir_ticks)[kind][bin][1], rows, __ATOMIC_RELAXED);
    __atomic_fetch_add(&(*ir_ticks)[kind][bin][2], ticks, __ATOMIC_RELAXED);
}
'''
def wrap(s, signature, name, arguments, kind, result='IrCheck'):
    assert signature in s, signature
    body_signature = signature.replace(name + '(', name + '_body(')
    s = s.replace(signature, body_signature, 1)
    end = s.index('\n}\n', s.index(body_signature)) + 3
    plain = signature.split(')) ', 1)[1] if signature.startswith('static __attribute__') else signature[len('static '):]
    wrapper = '\nstatic %s\n{\n    const uint64_t ticks_start = __rdtsc();\n    const %s ticks_result = %s_body(%s);\n    ir_ticks_add(%s, f->instruction_count, __rdtsc() - ticks_start);\n    return ticks_result;\n}\n' % (plain, result, name, arguments, kind)
    return s[:end] + wrapper + s[end:]
anchor = "// An opcode table's (BUSTER_IR_OP_TABLE bytes) entries of 16 opcodes, one vpermi2b of its two halves."
assert anchor in s
s = s.replace(anchor, helper + '\n' + anchor, 1)
s = wrap(s, 'static __attribute__((noinline, aligned(64))) IrCheck ir_check_rows(const IrFunction* f)', 'ir_check_rows', 'f', 'IR_TICKS_ROWS')
s = wrap(s, 'static __attribute__((noinline, aligned(64))) IrCheck ir_check_dominance(const IrFunction* f, const IrCfg* cfg, const IrDominance* dominance, Arena* scratch)', 'ir_check_dominance', 'f, cfg, dominance, scratch', 'IR_TICKS_DOMINANCE')
s = wrap(s, 'static bool ir_lowered_ordered(const IrFunction* f, Arena* scratch)', 'ir_lowered_ordered', 'f, scratch', 'IR_TICKS_ORDERED', 'bool')
open(p, 'w').write(s)
