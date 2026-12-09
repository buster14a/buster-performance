typedef struct S T; void f(int n, ...) { __builtin_va_list ap; __builtin_va_start(ap, n); (void)__builtin_va_arg(ap, T); }
