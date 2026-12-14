#include <stdio.h>
extern long double shared, table[3];
extern long double twice(long double);
long double (*hook)(long double) = twice;
long double local_zero;
static long double hidden_zero[2];
char sized[sizeof(long double) + _Alignof(long double)];
enum { N = sizeof(long double) };
int main(void)
{
    shared += 1.5L; table[1] *= shared; hidden_zero[1] = table[2] - 1; local_zero += hook(table[0]);
    printf("%Lg %Lg %Lg %Lg %Lg %d %d\n", shared, table[1], hidden_zero[1], local_zero, twice(shared) + hook(0.25L), (int)sizeof sized, N);
    return 0;
}
