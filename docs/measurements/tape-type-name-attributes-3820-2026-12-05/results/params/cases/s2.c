long run(long x) { return x + (long)sizeof(__attribute__((packed)) struct { int a; }); }
