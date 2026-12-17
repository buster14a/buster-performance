#include <stdio.h>
#define F(n) unsigned long n(void);
F(t1s) F(t1o) F(t2s) F(t2o) F(t3s) F(t3o) F(t4s) F(t4o) F(t5s) F(t6s) F(t6o)
int main(void)
{
#define P(n) printf("%-4s %lu\n", #n, n());
    P(t1s) P(t1o) P(t2s) P(t2o) P(t3s) P(t3o) P(t4s) P(t4o) P(t5s) P(t6s) P(t6o)
    return 0;
}
