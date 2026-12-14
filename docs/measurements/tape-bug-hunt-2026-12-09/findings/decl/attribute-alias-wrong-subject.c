int y;
void f(void) { int x __attribute__((alias("y"))); }
void g(int x __attribute__((alias("y"))));
typedef int T __attribute__((alias("y")));
struct S { int a __attribute__((alias("y"))); };
