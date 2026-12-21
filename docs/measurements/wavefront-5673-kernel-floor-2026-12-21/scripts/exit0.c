// A static program without libc that only exits: the floor of any process (buster#5673).
// build: clang -O2 -static -nostdlib -Wl,-e,start exit0.c -o exit0
__attribute__((naked, noreturn)) void start(void)
{
    __asm__("mov $231, %eax\n xor %edi, %edi\n syscall\n");
}
