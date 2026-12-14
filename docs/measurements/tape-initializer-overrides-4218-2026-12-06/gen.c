// Writes `int a[] = { [i] = 1, ... };` with N designators at even places, in ascending, descending or shuffled order
// (buster#4218's quadratic insertion). Usage: gen asc|desc|rand N > file.c
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv)
{
    int status = 1;
    if (argc == 3)
    {
        const uint32_t count = (uint32_t)strtoul(argv[2], NULL, 10);
        uint32_t* const order = malloc(sizeof(uint32_t) * (count != 0 ? count : 1u));
        for (uint32_t i = 0; i < count; i += 1)
        {
            order[i] = strcmp(argv[1], "desc") == 0 ? count - 1u - i : i;
        }
        uint64_t state = 0x9e3779b97f4a7c15u;
        for (uint32_t i = count; strcmp(argv[1], "rand") == 0 && i > 1u; i -= 1)
        {
            state = state * 6364136223846793005u + 1442695040888963407u;
            const uint32_t j = (uint32_t)((state >> 33) % i);
            const uint32_t swapped = order[i - 1u];
            order[i - 1u] = order[j];
            order[j] = swapped;
        }
        printf("int a[] = {\n");
        for (uint32_t i = 0; i < count; i += 1)
        {
            printf("    [%u] = 1,\n", order[i] * 2u);
        }
        printf("};\n");
        free(order);
        status = 0;
    }
    return status;
}
