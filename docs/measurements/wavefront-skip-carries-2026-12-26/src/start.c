// Floor experiment. No arguments, data, library or compiler code touched.
__attribute__((naked, noreturn)) void _start(void)
{
    __asm__ volatile ("xorl %edi, %edi\nmovl $60, %eax\nsyscall\nud2");
}
