int a[(char*)1];
enum E { A = (char*)0, B = 1 ? 2 : (char*)0 };
struct S { int w : (char*)3; };
_Alignas((char*)8) int x;
int f(int p[static (char*)1]);
int d[2] = { [(char*)1] = 1 };
typedef int V __attribute__((vector_size((char*)16)));
int y __attribute__((aligned((char*)8)));
