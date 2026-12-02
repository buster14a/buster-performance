#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    if (argc != 3) return 1;
    unsigned count = strtoul(argv[1], NULL, 10);
    unsigned units = strtoul(argv[2], NULL, 10);
    for (unsigned source = 0; source < 2; source++)
    {
        char file[32];
        snprintf(file, sizeof(file), "group%u.s", source);
        FILE *out = fopen(file, "w");
        if (!out) return 2;
        if (source == 0)
        {
            fputs(".text\n.globl _start\n_start:\n lea bounds(%rip),%rsi\n",out);
            fprintf(out," mov $%u,%%ecx\n",count);
            fputs("1: mov (%rsi),%rax\n mov 8(%rsi),%rdx\n sub %rax,%rdx\n cmp $16,%rdx\n jne 2f\n mov (%rax),%rdx\n cmp 8(%rax),%rdx\n jne 2f\n lea _start(%rip),%rdi\n cmp %rdi,%rdx\n jne 2f\n add $16,%rsi\n dec %ecx\n jne 1b\n xor %edi,%edi\n jmp 3f\n2: mov $1,%edi\n3: mov $60,%eax\n syscall\n.data\nbounds:\n",out);
            for (unsigned i = 0; i < count; i++)
                fprintf(out,".quad __start_grp%05u,__stop_grp%05u\n",i,i);
        }
        for (unsigned i = 0; i < count; i++)
            fprintf(out,".section grp%05u,\"aw\",@progbits\n.quad _start\n",source ? count-1-i : i);
        fputs(".section .note.GNU-stack,\"\",@progbits\n",out);
        if (fclose(out)) return 3;
    }
    for (unsigned u = 0; u < units; u++)
    {
        char file[32];
        snprintf(file,sizeof(file),"hooks%02u.c",u);
        FILE *out = fopen(file,"w");
        if (!out) return 4;
        fputs("extern volatile unsigned n;\n",out);
        if (u == 0)
        {
            fputs("volatile unsigned n;\n__attribute__((section(\"registry\"))) int first = 41;\n",out);
            fprintf(out,"extern int __start_registry[], __stop_registry[];\nint main(void) { return n != %u || __stop_registry - __start_registry != 2 || __start_registry[0]+__start_registry[1] != 42; }\n",units*256);
        }
        if (u == 1) fputs("__attribute__((section(\"registry\"))) int last = 1;\n",out);
        for (unsigned h = 0; h < 256; h++)
            fprintf(out,"__attribute__((constructor(%u),destructor(%u))) static void h%u(void) { n++; }\n",101+(h%37),101+(h%23),h);
        if (fclose(out)) return 5;
    }
    return 0;
}
