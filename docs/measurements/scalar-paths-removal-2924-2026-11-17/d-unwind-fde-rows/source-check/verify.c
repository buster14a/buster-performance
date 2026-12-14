#define main measure_main
#include "measure.c"
#undef main

static uint64_t random_word(uint64_t* seed)
{
    uint64_t word = *seed;
    word ^= word << 13;
    word ^= word >> 7;
    word ^= word << 17;
    *seed = word;
    return word;
}

int main(void)
{
    uint64_t seed = 0x13471517abcde;
    bool ok = true;
    uint32_t cases = 0;
    Fixture* fixture = &fixtures[0];
    for (uint32_t shape = 0; ok && shape < sizeof(ops) / sizeof(ops[0]); shape += 1)
    {
        for (uint32_t trial = 0; ok && trial < 25000; trial += 1)
        {
            const uint32_t count = (uint32_t)(random_word(&seed) % 65);
            setup(fixture, count, (uint32_t)(random_word(&seed) % 64), shape);
            uint32_t offset = 0;
            for (uint32_t i = 0; i < count; i += 1)
            {
                EmissionFrameRow* row = &fixture->rows[i];
                offset += (uint32_t)(random_word(&seed) % 65537);
                row->offset = offset;
                const uint32_t power = (uint32_t)(random_word(&seed) % 63);
                const uint64_t round = UINT64_C(1) << power;
                const uint64_t random = trial & 1 ? random_word(&seed) : round + (uint32_t)(trial % 3) - 1;
                switch (row->kind)
                {
                    case EMISSION_FRAME_CFA:
                    case EMISSION_FRAME_CFA_OFFSET:
                        row->value = (int64_t)(random & INT64_MAX);
                        break;
                    case EMISSION_FRAME_OFFSET:
                        row->value = (int64_t)(random & ~UINT64_C(7));
                        break;
                }
            }
            fixture->function.size = offset + 1;
            ok = verify(fixture);
            if (!ok)
            {
                fprintf(stderr, "mismatch after mutation at shape %u, trial %u\n", shape, trial);
            }
            cases += 1;
        }
    }
    printf("%u valid mutated fixture programs, %s\n", cases, ok ? "all agree with baseline" : "mismatch");
    return ok ? 0 : 1;
}
