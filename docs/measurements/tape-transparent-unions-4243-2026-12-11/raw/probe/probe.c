#include <stdarg.h>
struct fp { float x, y; };
struct ip { int a, b; };
typedef union __attribute__((transparent_union)) { struct fp p; struct ip q; } U;
typedef union __attribute__((transparent_union)) { short s; unsigned short u; } V;
void fixed_callee(U u);
void use_fixed(U u) { fixed_callee(u); }
void var_callee(int n, ...);
void use_var(U u) { var_callee(1, u); }
int read_va(int n, ...) { va_list ap; va_start(ap, n); U x = va_arg(ap, U); va_end(ap); return x.q.a; }
U ret(int v) { U u; u.q.a = v; u.q.b = v; return u; }
void takes_v(V v);
void use_v(int i) { takes_v(i); }
int callee_body(U u) { return u.q.a + u.q.b; }
