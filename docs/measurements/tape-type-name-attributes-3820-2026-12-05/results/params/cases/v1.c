typedef int v4 __attribute__((vector_size(16)));
long run(long x) { return x + (long)sizeof(int __attribute__((vector_size(16)))); }
