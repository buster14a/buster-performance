// S0 of buster's SPMD work: what the kernels share. See ../README.md.
#ifndef S0_H
#define S0_H
#include <immintrin.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define S0_KERNEL __attribute__((noinline))
#define S0_INLINE static inline __attribute__((always_inline))
#define S0_CAT_(a, b) a##_##b
#define S0_CAT(a, b) S0_CAT_(a, b)

enum
{
    S0_LIMIT = 256,      // iterations of the escape-time loop
};
#define S0_NONE UINT32_MAX // the end of a chain

// A chained hash table: bucket heads, then a key and a link for each node.
typedef struct Chains Chains;
struct Chains
{
    const uint32_t* head;
    const uint32_t* key;
    const uint32_t* next;
    uint32_t shift;
};

S0_INLINE uint32_t s0_hash(uint32_t key, uint32_t shift)
{
    return (key * UINT32_C(2654435761)) >> shift;
}
#endif
