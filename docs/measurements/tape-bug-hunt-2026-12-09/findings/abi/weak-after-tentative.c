/* A tentative definition followed by a weak redeclaration: clang and the full
 * pipeline (--no-tape) emit `a` GLOBAL (the attribute comes after the
 * definition and does not weaken it); the tape path keeps the unit and emits
 * it WEAK.  See weak-after-tentative.sh: with a second strong definition in
 * another object, clang's and --no-tape's objects fail to link (duplicate
 * symbol) while the tape object links and reads the other definition. */
#ifdef OTHER
int a = 7;
#else
#include <stdio.h>
int a;
__attribute__((weak)) extern int a;
int main(void)
{
    printf("%d\n", a);
    return 0;
}
#endif
