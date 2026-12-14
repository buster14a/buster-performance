// A function returning an empty struct: the tape path gives it a hidden result pointer in %rdi (the arguments
// move to %rsi, %rdx); clang, gcc and the full pipeline return nothing and pass the arguments in %rdi, %rsi.
#include <stdio.h>
struct E {};
struct E f(int a, long b);
extern int r;
#ifdef CALLER
int r;
int main(void) { struct E e = f(7, 9); (void)e; printf("%d\n", r); return r != 3; }
#endif
#ifdef CALLEE
struct E f(int a, long b) { struct E e; r = (a == 7) + 2 * (b == 9); return e; }
#endif
