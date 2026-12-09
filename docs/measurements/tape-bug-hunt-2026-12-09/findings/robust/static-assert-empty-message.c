_Static_assert(1,);
int f(void) { _Static_assert(1,); return 0; }
struct S { int a; _Static_assert(1,); };
