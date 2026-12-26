#include "types.h"
#include <stdio.h>
#include <stdint.h>
#define DECL(OP,A,B,T) int FN(OP,A,B,T)(A a, B b, T *out);
#define DEFINES(A,B,T) DECL(add,A,B,T) DECL(sub,A,B,T) DECL(mul,A,B,T)
PAIRS(DEFINES)
#define TEST(OP,A,B,T) do { T expected, actual; int e = __builtin_##OP##_overflow((A)a,(B)b,&expected); int r = FN(OP,A,B,T)((A)a,(B)b,&actual); if(e != r || expected != actual) { printf("wrong %s %s %s %s\\n",#OP,#A,#B,#T); return 1; } ++count; } while(0);
#define CASE(A,B,T) TEST(add,A,B,T) TEST(sub,A,B,T) TEST(mul,A,B,T)
static uint64_t state=0x9c5e1b4a1f2c3858ULL;
static uint64_t rnd(void) { state ^= state << 13; state ^= state >> 7; state ^= state << 17; return state; }
int main(void) {
    U edges[]={0,1,2,3,127,128,255,256,(U)1<<31,(U)1<<32,((U)1<<63)-1,(U)1<<63,((U)1<<64)-1,(U)1<<64,((U)1<<65)-1,(U)1<<65,((U)1<<127)-1,(U)1<<127,~(U)1,~(U)0};
    unsigned n=sizeof edges/sizeof edges[0], count=0;
    for(unsigned i=0;i<n*n+4000;i++) {
        U a=i<n*n?edges[i/n]:((U)rnd()<<64)|rnd();
        U b=i<n*n?edges[i%n]:((U)rnd()<<64)|rnd();
        PAIRS(CASE)
    }
    printf("%u checked operations\\n",count);
    return 0;
}
