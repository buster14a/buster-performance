long run(long x) { void *p = (void *)0; return x + (p ? ((long (* __attribute__((may_alias)))(long))p)(1) : 0); }
