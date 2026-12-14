#!/usr/bin/env python3
# Not for merge (#3449): TSC reads around the general inline expansion's splice of the callee's nodes, summed per route
# and per bin of the callee's instruction count, in a shared mapping of the file BUSTER_INLINE_TICKS names.
# Usage: ticks_patch.py TREE
import sys
p = sys.argv[1] + '/src/buster/compiler/ir_optimize_inline.c'
s = open(p).read()
helper = r'''
// TICKS (#3449, not for merge). The counters live in a shared mapping of the file BUSTER_INLINE_TICKS names, so that they
// outlive a process that leaves without running its exit handlers, and add up over the processes of a corpus.
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <x86intrin.h>
// Routes: 0 the parameters begin the body and are at most 16; 1 they begin it and are more; 2 they don't begin it.
typedef uint64_t IrInlineTicks[3][6][3];
static IrInlineTicks ir_inline_ticks_local;
static IrInlineTicks* ir_inline_ticks = &ir_inline_ticks_local;
__attribute__((constructor)) static void ir_inline_ticks_open(void)
{
    const char* path = getenv("BUSTER_INLINE_TICKS");
    if (path != NULL)
    {
        const int fd = open(path, O_RDWR | O_CREAT, 0644);
        if (fd >= 0)
        {
            if (ftruncate(fd, (off_t)sizeof(IrInlineTicks)) == 0)
            {
                void* mapping = mmap(NULL, sizeof(IrInlineTicks), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
                if (mapping != MAP_FAILED)
                {
                    ir_inline_ticks = (IrInlineTicks*)mapping;
                }
            }
            close(fd);
        }
    }
}
static void ir_inline_ticks_add(uint32_t route, uint32_t rows, uint64_t ticks)
{
    const uint32_t bin = rows < 16 ? 0 : rows < 32 ? 1 : rows < 64 ? 2 : rows < 128 ? 3 : rows < 512 ? 4 : 5;
    __atomic_fetch_add(&(*ir_inline_ticks)[route][bin][0], 1, __ATOMIC_RELAXED);
    __atomic_fetch_add(&(*ir_inline_ticks)[route][bin][1], rows, __ATOMIC_RELAXED);
    __atomic_fetch_add(&(*ir_inline_ticks)[route][bin][2], ticks, __ATOMIC_RELAXED);
}
'''
anchor = '// The splice\'s operand kinds (IrInlineKinds) from the IR\'s own operand tables'
assert anchor in s
s = s.replace(anchor, helper + '\n' + anchor, 1)
marker = sys.argv[2] if len(sys.argv) > 2 else None
one = '    ir_inline_splice(callee, shape, kinds, rewritten, inner_values, bases, block_base, cursor, &returns);\n'
start = s.index(one) if one in s else s.index('    if (shape->prefix == shape->parameters && shape->parameters <= 16)')
end = s.index('    rewritten->block_offsets[returns.continuation] = cursor->node;')
call = s[start:end]
s = s[:start] + '    const uint64_t ticks_start = __rdtsc();\n' + call + '    ir_inline_ticks_add(shape->prefix != shape->parameters ? 2 : shape->parameters > 16 ? 1 : 0, callee->instruction_count, __rdtsc() - ticks_start);\n' + s[end:]
open(p, 'w').write(s)
