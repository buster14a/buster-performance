// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Untimed chronological basic blocks for the same uninstrumented map.
// Codes are site + 1 in little endian. Zero terminates a process. Preserve
// all registers, flags and the red zone, including on an overflow call.
// No threads, asynchronous signal handlers or loaded plugins in this test.
static void log_block(unsigned site)
{
    insist(site < 65535u, "16-bit basic block code");
    fprintf(out, "\tmovq %%rcx, .Lchron_tmp(%%rip)\n"
                 "\tmovq .Lchron_index(%%rip), %%rcx\n"
                 "\tmovw $%u, .Lchron_end(,%%rcx,2)\n"
                 "\tleaq 1(%%rcx), %%rcx\n"
                 "\tmovq %%rcx, .Lchron_index(%%rip)\n"
                 "\tjrcxz .Lchron_slow%u\n\tjmp .Lchron_next%u\n"
                 ".Lchron_slow%u:\n"
                 "\tleaq -128(%%rsp), %%rsp\n\tcallq .Lchron_flush\n\tleaq 128(%%rsp), %%rsp\n"
                 ".Lchron_next%u:\n"
                 "\tmovq .Lchron_tmp(%%rip), %%rcx\n", site + 1u, site, site, site, site);
}

static void log_finish(void)
{
    fputs("\n\t.text\n.Lwf_report:\n\tpushq %rcx\n"
          "\tmovq .Lchron_index(%rip), %rcx\n"
          "\tmovw $0, .Lchron_end(,%rcx,2)\n"
          "\tleaq 1(%rcx), %rcx\n\tmovq %rcx, .Lchron_index(%rip)\n\tpopq %rcx\n"
          ".Lchron_flush:\n"
          "\tpushfq\n\tpushq %r11\n\tpushq %rcx\n"
          "\tpushq %rdi\n\tpushq %rsi\n\tpushq %rdx\n\tpushq %rax\n"
          "\tleaq .Lchron_buf(%rip), %rsi\n\tmovq .Lchron_index(%rip), %rcx\n"
          "\tleaq 524288(,%rcx,2), %rdx\n"
          "\tmovq $-262144, .Lchron_index(%rip)\n"
          ".Lchron_more:\n\tmovl $2, %edi\n\tmovl $1, %eax\n\tsyscall\n"
          "\ttestq %rax, %rax\n\tjle .Lchron_error\n\taddq %rax, %rsi\n"
          "\tsubq %rax, %rdx\n\tjne .Lchron_more\n\tpopq %rax\n\tjmp .Lchron_ok\n"
          ".Lchron_error:\n\tud2\n.Lchron_ok:\n\tpopq %rdx\n\tpopq %rsi\n\tpopq %rdi\n"
          "\tpopq %rcx\n\tpopq %r11\n\tpopfq\n\tretq\n"
          "\t.data\n\t.balign 8\n.Lchron_index:\n\t.quad -262144\n"
          "\t.bss\n\t.balign 64\n.Lchron_tmp:\n\t.zero 8\n"
          ".Lchron_buf:\n\t.zero 524288\n.Lchron_end:\n", out);
}
