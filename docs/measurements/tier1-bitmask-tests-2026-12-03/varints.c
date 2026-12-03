// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern unsigned char sqlite3GetVarint(const unsigned char *, unsigned long long *);

enum { count = 4096 };
static unsigned char encoded[count][9];
static unsigned long long values[count];
static unsigned char lengths[count];

static uint64_t next_value(uint64_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 7;
    *state ^= *state << 17;
    return *state;
}

static void prepare(unsigned min, unsigned max)
{
    uint64_t random = UINT64_C(0xe4dd9e7a12d74f53);
    for (unsigned i = 0; i < count; ++i) {
        unsigned length = min + next_value(&random) % (max - min + 1);
        uint64_t value = next_value(&random);
        if (length < 9)
            value &= (UINT64_C(1) << (7 * length)) - 1;
        if (length > 1)
            value |= UINT64_C(1) << (7 * (length - 1));
        values[i] = value;
        lengths[i] = length;
        for (unsigned j = length; j > 0; --j) {
            unsigned bits = (j == 9) ? 8 : 7;
            encoded[i][j - 1] = (value & ((1u << bits) - 1)) | (j < length ? 0x80 : 0);
            value >>= bits;
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    if (strcmp(argv[1], "verify") == 0) {
        for (unsigned len = 1; len <= 9; ++len) {
            prepare(len, len);
            for (unsigned i = 0; i < count; ++i) {
                unsigned long long value = 0;
                unsigned length = sqlite3GetVarint(encoded[i], &value);
                if (length != lengths[i] || value != values[i])
                    return 1;
            }
        }
        puts("36864 varints verified");
        return 0;
    }
    if (strcmp(argv[1], "short") == 0) prepare(1, 2);
    else if (strcmp(argv[1], "mixed") == 0) prepare(1, 9);
    else if (strcmp(argv[1], "long") == 0) prepare(5, 9);
    else if (strcmp(argv[1], "nine") == 0) prepare(9, 9);
    else return 2;
    uint64_t checksum = 0;
    for (unsigned round = 0; round < 2048; ++round) {
        for (unsigned i = 0; i < count; ++i) {
            unsigned long long value;
            unsigned length = sqlite3GetVarint(encoded[i], &value);
            checksum += value + length;
        }
    }
    printf("%016llx\n", (unsigned long long)checksum);
    return 0;
}
