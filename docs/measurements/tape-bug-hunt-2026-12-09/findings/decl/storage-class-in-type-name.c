struct S { int a; };
int x = _Generic(1, static int: 1, default: 2);
unsigned long y = __builtin_offsetof(extern struct S, a);
int f(int n, ...) { __builtin_va_list ap; __builtin_va_start(ap, n); return __builtin_va_arg(ap, typedef int); }
