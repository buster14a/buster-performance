#include <stdio.h>
__int128 s1(void), s2(int), s3(void), s4(int); long s5(int);
int main(void) { printf("%lld %lld %lld %lld %ld\n", (long long)s1(), (long long)s2(2), (long long)s3(), (long long)s4(2), s5(2)); return 0; }
