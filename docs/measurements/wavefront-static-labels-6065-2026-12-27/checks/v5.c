int sum(int n) { int s = 0; while (n > 0) { s += n; n -= 1; } return s; }
long ask(long n) { void* t; long r; __asm__ __volatile__("mov %%fs:0,%0" : "=r"(t));
                   __asm__ __volatile__("syscall" : "=a"(r) : "a"(n) : "rcx", "r11", "memory"); return r; }
int dispatch(void) { static void* p = &&hit; goto *p; hit: return 42; }
