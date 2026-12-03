#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
unsigned mapped(unsigned);
int main(int argc, char **argv)
{
    if (argc != 2) { return 2; }
    unsigned count = (unsigned)strtoul(argv[1], NULL, 10);
    uint64_t digest = 0;
    for (unsigned seed = 0; seed < 61; ++seed) {
        uint32_t n = seed * 716817989u;
        for (unsigned pass = 0; pass < 3; ++pass) {
            const unsigned multiplier[] = {1, 289, 787}, offset[] = {0, 3, 11};
            for (unsigned i = 0; i < count; ++i) {
                unsigned file = (i * multiplier[pass] + offset[pass]) & (count - 1);
                n = n * 33u + (3 * file + pass + 10);
            }
        }
        uint32_t result = mapped(seed * 716817989u);
        if (result != n) { return 1; }
        digest = digest * 31 + result;
    }
    printf("%u names, 61 mapped calls, checksum=%016" PRIx64 "\n", count, digest);
    return 0;
}
