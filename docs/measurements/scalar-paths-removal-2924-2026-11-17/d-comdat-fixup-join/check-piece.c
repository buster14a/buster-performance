#include "buster/compiler/main_unit_link.c"

#if BUSTER_SANITIZER_RESOURCES
LaneTestResources lane_test_resources;
#endif
int main(void)
{
    const uint32_t sizes[] = { 0, 1, 7, 8, 9, 15, 16, 17, 127, 255, 256 };
    uint32_t checked = 0;
    for (uint32_t i = 0; i < BUSTER_ARRAY_LENGTH(sizes); i += 1)
    {
        const uint32_t count = sizes[i];
        if (!bind_test_piece_symbols(count, false, count) || !bind_test_piece_symbols(count, true, count))
        {
            fprintf(stderr, "valid COMDAT case %u failed\n", count);
            return 1;
        }
        checked += 2;
        for (uint32_t failure = 0; failure < count; failure += 1)
        {
            if (!bind_test_piece_symbols(count, true, failure))
            {
                fprintf(stderr, "discarded COMDAT target at %u of %u failed\n", failure, count);
                return 1;
            }
            checked += 1;
        }
    }
    printf("%u COMDAT join checks passed\n", checked);
    return 0;
}
