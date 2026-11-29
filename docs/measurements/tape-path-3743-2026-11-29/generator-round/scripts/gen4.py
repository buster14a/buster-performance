# gen4.py N: d_calls.c, the dispatch a processor is told and does not predict. The stream's handlers are the ones of
# gen3.py's programs (a counter in memory, three operations on an accumulator), each an ordinary function that
# returns; the dispatch is a line of `call` instructions written for a window of the stream, one a token, and run
# once. A direct call's target is in its bytes and its return is the return stack's: nothing is predicted from
# history. N handlers; the accumulator lives in r12.
import sys
N = int(sys.argv[1])
o = ['#define _GNU_SOURCE\n#include <stdint.h>\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <sys/mman.h>\n',
     'uint64_t counts[4096];\n', '__asm__(".text\\n"\n']
for k in range(N):
    o.append(f'    ".p2align 4\\nh_{k}:\\n addq ${k*2+1}, counts+{8*k}(%rip)\\n mov %r12, %rax\\n shr ${k%13+1}, %rax\\n xor ${k*7919+13}, %r12\\n add %rax, %r12\\n ret\\n"\n')
o.append('    ".p2align 4\\nrun_chain:\\n push %r12\\n push %rbx\\n push %rbx\\n mov %rsi, %r12\\n call *%rdi\\n mov %r12, %rax\\n pop %rbx\\n pop %rbx\\n pop %r12\\n ret\\n");\n')
o.append('extern uint64_t run_chain(void* code, uint64_t acc);\n')
for k in range(N):
    o.append(f'extern void h_{k}(void);\n')
o.append('static void (*const table[%d])(void) = { %s };\n' % (N, ', '.join(f'h_{k}' for k in range(N))))
o.append(r'''
// argv: FILE WIDTH WINDOW BUFFERS FORM. WIDTH 1 or 2 bytes an id; WINDOW tokens a line of calls (0: the whole stream);
// BUFFERS lines' buffers used in turn; FORM 0: `call`, 1: `mov esi, imm32; call`, 2: `mov rdi, rbx; mov esi, imm32; call`.
int main(int argc, char** argv)
{
    FILE* f = fopen(argv[1], "rb");
    const int width = atoi(argv[2]);
    static uint8_t raw[4000000 + 64];
    const size_t bytes = fread(raw, 1, 4000000, f);
    fclose(f);
    const size_t n = bytes / (size_t)width;
    size_t window = argc > 3 ? (size_t)atol(argv[3]) : 0;
    window = window == 0 ? n : window;
    const size_t buffers = argc > 4 ? (size_t)atol(argv[4]) : 1;
    const int form = argc > 5 ? atoi(argv[5]) : 0;
    const size_t stub = form == 0 ? 5 : form == 1 ? 10 : 13;
    const size_t each = (window * stub + 1 + 4095) & ~(size_t)4095;
    uint8_t* const code = (uint8_t*)mmap((void*)0x10000000, each * buffers, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE | MAP_POPULATE, -1, 0);
    if (code == MAP_FAILED) { perror("mmap"); return 1; }
    uint64_t acc = 0;
    size_t turn = 0;
    for (size_t first = 0; first < n; first += window, turn += 1)
    {
        const size_t count = n - first < window ? n - first : window;
        uint8_t* const line = code + (turn % buffers) * each;
        uint8_t* p = line;
        for (size_t i = 0; i < count; i += 1)
        {
            const uint32_t id = width == 1 ? raw[first + i] : (uint32_t)raw[2 * (first + i)] | ((uint32_t)raw[2 * (first + i) + 1] << 8);
            if (form == 2) { p[0] = 0x48; p[1] = 0x89; p[2] = 0xdf; p += 3; }
            if (form != 0) { p[0] = 0xbe; memcpy(p + 1, &id, 4); p += 5; }
            const int32_t rel = (int32_t)((intptr_t)table[id] - (intptr_t)(p + 5));
            p[0] = 0xe8;
            memcpy(p + 1, &rel, 4);
            p += 5;
        }
        *p = 0xc3;
        acc = run_chain(line, acc);
    }
    printf("ids %zu acc %llu\n", n, (unsigned long long)acc);
    return 0;
}
''')
sys.stdout.write(''.join(o))
