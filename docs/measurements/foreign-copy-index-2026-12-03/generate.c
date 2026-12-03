#include <stdio.h>
#include <stdlib.h>

// Generate one PIE input and one or two libraries with matching data layouts.
int main(int argc, char** argv)
{
    if (argc != 4) return 1;
    const unsigned copies = strtoul(argv[1], NULL, 10);
    const unsigned libraries = strtoul(argv[2], NULL, 10);
    const unsigned extra = strtoul(argv[3], NULL, 10);
    if (libraries < 1 || libraries > 2 || copies > 65536 || extra > 65536) return 1;
    FILE* program = fopen("main.s", "w");
    if (program == NULL) return 2;
    fputs(".text\n.globl _start\n_start:\n", program);
    for (unsigned l = 0; l < libraries; l++)
    {
        char file[32];
        snprintf(file, sizeof(file), "lib%u.s", l);
        FILE* library = fopen(file, "w");
        if (library == NULL) return 2;
        fputs(".data\n", library);
        for (unsigned i = 0; i < copies + extra; i++)
        {
            char name[32], alias[32];
            snprintf(name, sizeof(name), "value%u_%05u", l, i);
            snprintf(alias, sizeof(alias), "alias%u_%05u", l, i);
            const unsigned value = 100000 * l + i + 1;
            fprintf(library, ".globl %s\n.type %s,@object\n.size %s,4\n%s: .long %u\n", name, name, name, name, value);
            fprintf(library, ".weak %s\n.type %s,@object\n.size %s,4\n.set %s,%s\n", alias, alias, alias, alias, name);
            if (i < copies)
            {
                fprintf(program, "cmpl $%u,%s(%%rip)\njne .Lfail\n", value, name);
                if (i % 3 == 0)
                    fprintf(program, "lea %s(%%rip),%%rax\nlea %s(%%rip),%%rdx\ncmp %%rdx,%%rax\njne .Lfail\n", name, alias);
            }
        }
        fputs(".section .note.GNU-stack,\"\",@progbits\n", library);
        if (fclose(library)) return 3;
    }
    fputs("xor %edi,%edi\njmp .Lexit\n.Lfail: mov $1,%edi\n.Lexit: mov $60,%eax\nsyscall\n.section .note.GNU-stack,\"\",@progbits\n", program);
    return fclose(program) != 0;
}
