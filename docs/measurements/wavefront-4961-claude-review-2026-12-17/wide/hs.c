#include <stdio.h>
#define F(n) unsigned long n(void);
F(s01) F(s02) F(s03) F(s04) F(s05) F(s06) F(o01) F(o02) F(o06) F(c01) F(c02) F(c03) F(c04) F(c05) F(c06)
int main(void)
{
#define P(n) printf("%-4s %lu\n", #n, n());
    P(s01) P(s02) P(s03) P(s04) P(s05) P(s06) P(o01) P(o02) P(o06) P(c01) P(c02) P(c03) P(c04) P(c05) P(c06)
    return 0;
}
