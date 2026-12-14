int x __attribute__((unused used));
int f(void) __attribute__((noinline cold));
struct S { int a; } __attribute__((packed aligned(8)));
