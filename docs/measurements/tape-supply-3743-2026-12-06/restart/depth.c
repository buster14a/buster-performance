// depth.c BLOCKS MODE COUNT DEPTH: restart.c with the jump's target made late. A block is one 64-byte line of 19
// instructions: 14 - DEPTH additions on four registers, the load of the next block's address, DEPTH multiplications
// of that address by one (three cycles each, one after the other), then the indirect jump. With every jump predicted
// (MODE cycle) the multiplications are beside the work: nothing waits for them. With every jump mispredicted (MODE
// random) the jump is found wrong 3 x DEPTH cycles later, and the wrong path is fetched and run for as long.
// What a misprediction costs by how late its branch is resolved, and how many ops it throws away:
// perf stat -e cycles:u,ex_ret_brn_misp:u,de_src_op_disp.all:u,ex_ret_ops:u ./depth 256 random 20000000 4
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#define SEQUENCE (1u << 20)

static uint64_t state = 0x9e3779b97f4a7c15ull;

static uint64_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

int main(int argc, char** argv)
{
    int result = 1;
    if (argc >= 5)
    {
        const uint64_t blocks = strtoull(argv[1], NULL, 10);
        const int random_order = strcmp(argv[2], "random") == 0;
        const uint64_t count = strtoull(argv[3], NULL, 10);
        const uint64_t depth = strtoull(argv[4], NULL, 10);
        const uint64_t code_size = (blocks + 2) * 64;
        uint8_t* const code = mmap(NULL, code_size, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        void** const sequence = malloc((SEQUENCE + 1) * sizeof(void*));
        uint64_t* const order = malloc(blocks * sizeof(uint64_t));
        if (code != MAP_FAILED && sequence != NULL && order != NULL && blocks >= 2 && depth <= 8)
        {
            // entry(first block, the sequence from its second entry, the count): rbx and rbp saved, r10 the count, ecx 1
            static const uint8_t entry[] = { 0x53, 0x55, 0x49, 0x89, 0xd2, 0xb9, 0x01, 0x00, 0x00, 0x00, 0xff, 0xe7 };
            static const uint8_t leave[] = { 0x5d, 0x5b, 0xc3 };
            static const uint8_t adds[] = { 0x01, 0xc8, 0x01, 0xcb, 0x01, 0xcf, 0x01, 0xcd };   // add eax, ebx, edi, ebp, ecx
            memset(code, 0xcc, code_size);
            memcpy(code, entry, sizeof(entry));
            uint8_t* const exit_stub = code + (blocks + 1) * 64;
            memcpy(exit_stub, leave, sizeof(leave));
            for (uint64_t b = 0; b < blocks; b += 1)
            {
                uint8_t* const start = code + (b + 1) * 64;
                uint8_t* p = start;
                for (uint64_t i = 0; i < 14 - depth; i += 1)
                {
                    memcpy(p, adds + (i % 4) * 2, 2);
                    p += 2;
                }
                *p++ = 0x48; *p++ = 0x8b; *p++ = 0x16;                   // mov rdx, [rsi]
                for (uint64_t i = 0; i < depth; i += 1)
                {
                    *p++ = 0x48; *p++ = 0x6b; *p++ = 0xd2; *p++ = 0x01;  // imul rdx, rdx, 1
                }
                *p++ = 0x48; *p++ = 0x83; *p++ = 0xc6; *p++ = 0x08;      // add rsi, 8
                *p++ = 0x49; *p++ = 0xff; *p++ = 0xca;                   // dec r10
                *p++ = 0x0f; *p++ = 0x84;                                // jz the exit
                const int32_t distance = (int32_t)(exit_stub - (p + 4));
                memcpy(p, &distance, 4);
                p += 4;
                *p++ = 0xff; *p++ = 0xe2;                                // jmp rdx
                if (p > start + 64)
                {
                    abort();
                }
            }
            for (uint64_t b = 0; b < blocks; b += 1)
            {
                order[b] = b;
            }
            for (uint64_t b = blocks - 1; b > 0; b -= 1)
            {
                const uint64_t other = next_random() % (b + 1);
                const uint64_t held = order[b];
                order[b] = order[other];
                order[other] = held;
            }
            // SEQUENCE is cut to a whole number of turns of the fixed order, so that a pass ends where the next begins
            const uint64_t length = random_order ? SEQUENCE : SEQUENCE / blocks * blocks;
            for (uint64_t i = 0; i <= length; i += 1)
            {
                const uint64_t b = random_order ? next_random() % blocks : order[i % blocks];
                sequence[i] = code + (b + 1) * 64;
            }
            void (*run)(void*, void**, uint64_t) = (void (*)(void*, void**, uint64_t))(void*)code;
            uint64_t left = count;
            while (left > 0)
            {
                const uint64_t pass = left < length ? left : length;
                run(sequence[0], sequence + 1, pass);
                left -= pass;
            }
            result = 0;
        }
    }
    else
    {
        fprintf(stderr, "usage: depth BLOCKS cycle|random COUNT DEPTH\n");
    }
    return result;
}
