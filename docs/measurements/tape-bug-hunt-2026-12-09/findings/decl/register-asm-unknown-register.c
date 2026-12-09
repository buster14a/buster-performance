void f(void) { register int x __asm__("nosuch") = 0; (void)x; }
