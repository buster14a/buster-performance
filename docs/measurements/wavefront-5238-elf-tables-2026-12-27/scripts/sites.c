// Cycle samples from stock/*.pcs in the exact 44984253b buster-cc whose SHA-256 is in the record.
// objdump -d -Mintel --disassemble=wf_build_elf. Callers are return address minus 1.
// Within a single fused loop PC ranges are indicative only, especially across a cache miss.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* const names[] = { "text", "rodata", "data", "tdata", "names", "prefetch", "lookup_copy", "sym_remap", "rela_text", "rela_data", "other_body" };

static void read_samples(const char* path)
{
    FILE* f = fopen(path, "r");
    if (f == NULL)
    {
        perror(path);
        exit(1);
    }
    unsigned count[11] = { 0 };
    unsigned n;
    char kind[64];
    char arg[256];
    char line[1024];
    unsigned pc;
    while (fgets(line, sizeof(line), f))
    {
        int fields = sscanf(line, "%u %63s %255s %x", &n, kind, arg, &pc);
        if (fields == 4 && strcmp(kind, "copy") == 0 && strcmp(arg, "wf_build_elf") == 0)
        {
            switch (pc)
            {
                case 0x4b94f1: count[0] += n; break;
                case 0x4b956f: count[1] += n; break;
                case 0x4b95fe: count[2] += n; break;
                case 0x4b967b: count[3] += n; break;
                case 0x4b984f: count[4] += n; break;
                default: fprintf(stderr, "other copy %x %u\n", pc, n); break;
            }
        }
        if (fields == 3 && strcmp(kind, "body") == 0)
        {
            pc = (unsigned)strtoul(arg, NULL, 16);
            if (pc >= 0x4b990b && pc < 0x4b9954)
            {
                count[5] += n;
            }
            else if ((pc >= 0x4b97e0 && pc < 0x4b987b) || (pc >= 0x4b99a0 && pc < 0x4b9a00) || (pc >= 0x4ba82f && pc < 0x4ba876))
            {
                count[6] += n;
            }
            else if ((pc >= 0x4b97e0 && pc < 0x4b9a1e) || (pc >= 0x4ba81a && pc < 0x4ba82f))
            {
                count[7] += n;
            }
            else if (pc >= 0x4b9a9c && pc < 0x4b9cbf)
            {
                count[8] += n;
            }
            else if ((pc >= 0x4b9cbf && pc < 0x4b9d19) || (pc >= 0x4ba40d && pc < 0x4ba5e3))
            {
                count[9] += n;
            }
            else
            {
                count[10] += n;
            }
        }
    }
    fclose(f);
    printf("%s", path);
    for (unsigned i = 0; i < 11; i += 1)
    {
        printf("\t%u", count[i]);
    }
    putchar('\n');
}

int main(int argc, char** argv)
{
    printf("input");
    for (unsigned i = 0; i < 11; i += 1)
    {
        printf("\t%s", names[i]);
    }
    putchar('\n');
    for (int i = 1; i < argc; i += 1)
    {
        read_samples(argv[i]);
    }
    return 0;
}
