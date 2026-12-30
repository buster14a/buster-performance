_Atomic(__int128) a;
_Atomic(long double) b;
_Atomic(long) c;
static int addr, value;
static _Atomic(long) *target(void) { ++addr; return &c; }
static __int128 arg(void) { ++value; return 3; }
void f(void) { a += (__int128)1; }
void g(void) { b += (long double)1; }
int h(void) { *target() += arg(); return addr == 1 && value == 1; }
