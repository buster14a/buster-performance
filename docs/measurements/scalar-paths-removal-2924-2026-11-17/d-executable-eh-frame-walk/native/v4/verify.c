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
    uint64_t seed = 9021475389ull;
    bool ok = true;
    uint32_t cases = 0;
    Fixture* fixture = &fixtures[0];
    int32_t baseline[2 * MOST];
    for (uint32_t shape = 0; ok && shape < 5; shape += 1)
    {
        for (uint32_t trial = 0; ok && trial < 24000; trial += 1)
        {
            const uint32_t count = (uint32_t)(random_word(&seed) % 25);
            const uint32_t align = (uint32_t)(random_word(&seed) % 64);
            const uint32_t row = count == 0 ? 0 : (uint32_t)(random_word(&seed) % count);
            setup(fixture, count, align, shape);
            switch (trial % 8)
            {
                case 0:
                    fixture->size = random_word(&seed) % (fixture->size + 1);
                    break;
                case 1:
                    fixture->atom[random_word(&seed) % fixture->size] ^= (uint8_t)random_word(&seed);
                    break;
                case 2:
                    if (count != 0)
                    {
                        put32(fixture->atom + fixture->starts[row] + 4, (uint32_t)random_word(&seed));
                    }
                    break;
                case 3:
                    if (count != 0)
                    {
                        put32(fixture->atom + fixture->starts[row], (uint32_t)(random_word(&seed) % 100));
                    }
                    break;
                case 4:
                    if (fixture->fixups != 0)
                    {
                        fixture->kinds[random_word(&seed) % fixture->fixups] &= BUSTER_LINK_FIXUP_WIDE;
                    }
                    break;
                case 5:
                    if (fixture->fixups != 0)
                    {
                        fixture->fixups = (uint32_t)(random_word(&seed) % fixture->fixups);
                    }
                    break;
                case 6:
                    if (fixture->fixups != 0)
                    {
                        fixture->wide[random_word(&seed) % fixture->fixups] = INT64_MAX;
                    }
                    break;
                default:
                    break;
            }
            memset(baseline, 0x5a, sizeof(baseline));
            memset(fixture->entries, 0x5a, sizeof(fixture->entries));
            const uint32_t base_count = executable_eh_frame_walk_base(&fixture->link, 0, 0, 0, 0);
            const uint32_t head_count = executable_eh_frame_walk_head(&fixture->link, 0, 0, 0, 0);
            const uint32_t base_entries = executable_eh_frame_walk_base(&fixture->link, 0, baseline, 0x1000, 0x2000);
            const uint32_t head_entries = executable_eh_frame_walk_head(&fixture->link, 0, fixture->entries, 0x1000, 0x2000);
            ok = base_count == head_count && base_entries == head_entries && memcmp(baseline, fixture->entries, sizeof(baseline)) == 0;
            if (!ok)
            {
                fprintf(stderr, "mismatch after mutation at shape %u, trial %u\n", shape, trial);
            }
            cases += 1;
        }
    }
    printf("%u mutation cases, %s\n", cases, ok ? "all agree with baseline" : "mismatch");
    return ok ? 0 : 1;
}
