#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    char* end = NULL;
    const unsigned long count = argc == 2 ? strtoul(argv[1], &end, 10) : 0;
    int status = 1;
    if (count > 0 && count <= 65536 && *end == '\0')
    {
        puts("extern unsigned publish(unsigned);\nunsigned dispatch(unsigned x) {\nunsigned value;\nswitch (x) {");
        for (unsigned i = 0; i < count; i += 1)
        {
            const uint32_t value = (i * UINT32_C(2654435761)) & UINT32_C(0x7fffffff);
            printf("case %u: value = %uu; break;\n", i, (unsigned)value);
        }
        puts("default: value = 123; break;\n}\nreturn publish(value);\n}");
        status = fflush(stdout) == 0 ? 0 : 1;
    }
    return status;
}
