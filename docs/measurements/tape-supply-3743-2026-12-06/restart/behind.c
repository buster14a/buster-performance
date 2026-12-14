// behind.c BLOCKS MODE COUNT CHAIN KIND LATE: depth.c with work that outlasts the jump. A block is two 64-byte lines
// of 12 + CHAIN + LATE instructions: a move, six additions on three registers, CHAIN multiplications of rax by one
// (three cycles each, one after the other), the load of the next block's address, LATE multiplications of that
// address by one, then the indirect jump. The jump waits for its target alone, never for the chain, so with a chain
// longer than the jump's own wait the chain is still under way when a mispredicted jump is found out.
// KIND carried: the chain goes on from block to block: the next block's work waits for this block's.
// KIND local:   each block starts its chain anew (mov eax, ecx): the next block's work waits for nothing.
// What a misprediction costs when older work outlasts its branch, with the right path waiting for that work and
// without: perf stat -e cycles:u,ex_ret_brn_misp:u ./behind 128 random 20000000 8 carried 0
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#define SEQUENCE (1u << 20)
#define BLOCK 128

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
    if (argc >= 7)
    {
        const uint64_t blocks = strtoull(argv[1], NULL, 10);
        const int random_order = strcmp(argv[2], "random") == 0;
        const uint64_t count = strtoull(argv[3], NULL, 10);
        const uint64_t chain = strtoull(argv[4], NULL, 10);
        const int carried = strcmp(argv[5], "carried") == 0;
        const uint64_t late = strtoull(argv[6], NULL, 10);
        const uint64_t code_size = (blocks + 2) * BLOCK;
        uint8_t* const code = mmap(NULL, code_size, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        void** const sequence = malloc((SEQUENCE + 1) * sizeof(void*));
        uint64_t* const order = malloc(blocks * sizeof(uint64_t));
        if (code != MAP_FAILED && sequence != NULL && order != NULL && blocks >= 2 && chain + late <= 23)
        {
            // entry(first block, the sequence from its second entry, the count): rbx and rbp saved, r10 the count,
            // ecx and eax 1
            static const uint8_t entry[] = { 0x53, 0x55, 0x49, 0x89, 0xd2, 0xb9, 0x01, 0x00, 0x00, 0x00, 0xb8, 0x01, 0x00, 0x00, 0x00, 0xff, 0xe7 };
            static const uint8_t leave[] = { 0x5d, 0x5b, 0xc3 };
            static const uint8_t adds[] = { 0x01, 0xcb, 0x01, 0xcf, 0x01, 0xcd };   // add ebx, edi, ebp, ecx
            memset(code, 0xcc, code_size);
            memcpy(code, entry, sizeof(entry));
            uint8_t* const exit_stub = code + (blocks + 1) * BLOCK;
            memcpy(exit_stub, leave, sizeof(leave));
            for (uint64_t b = 0; b < blocks; b += 1)
            {
                uint8_t* const start = code + (b + 1) * BLOCK;
                uint8_t* p = start;
                if (carried)
                {
                    *p++ = 0x41; *p++ = 0x89; *p++ = 0xc8;               // mov r8d, ecx: an instruction beside the chain
                }
                else
                {
                    *p++ = 0x89; *p++ = 0xc8;                            // mov eax, ecx: the chain begins anew
                }
                for (uint64_t i = 0; i < 6; i += 1)
                {
                    memcpy(p, adds + (i % 3) * 2, 2);
                    p += 2;
                }
                for (uint64_t i = 0; i < chain; i += 1)
                {
                    *p++ = 0x48; *p++ = 0x6b; *p++ = 0xc0; *p++ = 0x01;  // imul rax, rax, 1
                }
                *p++ = 0x48; *p++ = 0x8b; *p++ = 0x16;                   // mov rdx, [rsi]
                for (uint64_t i = 0; i < late; i += 1)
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
                if (p > start + BLOCK)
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
                sequence[i] = code + (b + 1) * BLOCK;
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
        fprintf(stderr, "usage: behind BLOCKS cycle|random COUNT CHAIN carried|local LATE\n");
    }
    return result;
}
