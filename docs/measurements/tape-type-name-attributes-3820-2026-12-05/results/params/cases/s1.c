long run(long x) { return x + (long)sizeof(struct { int a __attribute__((aligned(8))); }); }
