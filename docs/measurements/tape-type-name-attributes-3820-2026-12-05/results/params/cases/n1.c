long run(long x) { void *p = (void *)0; return x + (p ? ((__attribute__((noreturn)) long (*)(long))p)(1) : 0); }
