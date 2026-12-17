void _start(void)
{
    __asm__ volatile("mov $231, %%eax\nxor %%edi, %%edi\nsyscall\n" ::: "rax", "rdi");
    __builtin_unreachable();
}
