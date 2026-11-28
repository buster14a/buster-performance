#define M16(x) x
int a = M16 ( 1000 + __LINE__
 + 2000 );
#define A(e) ((e) ? 0 : __LINE__)
int f(int x) { return A(x &&
 x); }
