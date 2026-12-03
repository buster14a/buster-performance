#include "divisors.h"
#include <inttypes.h>
#include <stdio.h>
int main(void)
{
    puts("typedef unsigned int W; typedef unsigned long L;");
    for (unsigned w=32;w<=64;w+=32) {
        const char *t=w==32?"W":"L"; const char *s=w==32?"U":"UL";
        for(unsigned i=0;i<divisor_count;++i) {
            uint64_t d=divisor_at(i,w);
            printf("static %s q%u_%u(%s x){return x/%" PRIu64 "%s;}\n",t,w,i,t,d,s);
            printf("static %s r%u_%u(%s x){return x%%%" PRIu64 "%s;}\n",t,w,i,t,d,s);
            printf("static %s z%u_%u(%s x,%s y,%s *calls){(*calls)++; return (x+y)*((x/%" PRIu64 "%s)^(y%%%" PRIu64 "%s)) + (x^(y/%" PRIu64 "%s));}\n",t,w,i,t,t,t,d,s,d,s,d,s);
        }
        for (unsigned k=0;k<2;++k) {
            char kind=k?'r':'q';
            printf("%s (*%c%u[%u])(%s)={",t,kind,w,divisor_count,t);
            for(unsigned i=0;i<divisor_count;++i) printf("%c%u_%u,",kind,w,i);
            puts("};");
        }
        printf("%s (*z%u[%u])(%s,%s,%s*)={",t,w,divisor_count,t,t,t);
        for(unsigned i=0;i<divisor_count;++i) printf("z%u_%u,",w,i);
        puts("};");
    }
    puts("unsigned long compound(unsigned long *p, unsigned long d) { unsigned long a=*p; *p++%=7ul; return *p/10ul+a/d; }");
    return ferror(stdout)!=0;
}
