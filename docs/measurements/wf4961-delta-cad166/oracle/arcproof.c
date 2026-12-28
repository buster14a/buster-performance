// Check selection and reduction order for the 32-bit prefix/suffix representation.
#include <stdio.h>
#include <stdint.h>
#include <immintrin.h>

static int check(uint32_t d, uint32_t ops, uint32_t lengths)
{
    uint32_t opens=0,unary=0,close=0,fields=0,p=0,stack[16],expect=0;
    for(uint32_t j=0;j<=d;j++)
    {
        if(j!=0)opens|=1u<<p++;
        stack[j]=32u;
        if((ops>>j)&1u)
        {
            stack[j]=p;
            unary|=1u<<p++;
        }
    }
    const unsigned atom=p++;
    for(uint32_t j=d+1;j--;)
    {
        unsigned n=(lengths>>(2*j))&3u;
        if(p+2*n+1>=32)return 0;
        for(unsigned a=0;a<n;a++)
        {
            fields|=1u<<p;
            p+=2;
        }
        if(stack[j]!=32u)expect|=1u<<p;
        if(j!=0)close|=1u<<p++;
    }
    if(p>=31u)return 0;
    const uint32_t front=(1u<<atom)-1u;
    const uint32_t depth=__builtin_popcount(opens);
    close|=1u<<p;
    const uint32_t unmatched=_pdep_u32(1u<<depth,close);
    const uint32_t suffix=fields|(fields<<1)|close;
    const uint32_t stop=_tzcnt_u32(unmatched|~(suffix|(front*2u+1u)));
    const uint32_t inside=_pext_u32(unary>>1,opens);
    const uint32_t rev=__builtin_bitreverse32(inside)>>((0u-depth)&31u);
    const uint32_t reduce=_pdep_u32(rev,close)|((unary&1u)<<stop);
    if(p!=stop||expect!=reduce||((reduce&fields)!=0))return -1;
    uint32_t actions=reduce|fields,order=0,order2=0,n=0;
    for(uint32_t j=d+1;j--;)
    {
        unsigned width=(lengths>>(2*j))&3u;
        n+=width;
        if(stack[j]!=32u)order|=1u<<n++;
    }
    n=0;
    while(actions)
    {
        unsigned first=actions&-actions;
        if(reduce&first)order2|=1u<<n;
        ++n;
        actions^=first;
    }
    return order==order2 ? 1 : -2;
}

int main(void)
{
    uint64_t passed=0;
    for(unsigned d=0;d<=8;d++)
    {
        for(unsigned ops=0;ops<(2u<<d);ops++)
        {
            for(unsigned lengths=0;lengths<(4u<<(2*d));lengths++)
            {
                int status=check(d,ops,lengths);
                if(status<0){printf("mismatch depth %u ops %x lengths %x\n",d,ops,lengths);return 1;}
                passed+=status;
            }
        }
        printf("depth <=%u %lu windows\n",d,(unsigned long)passed);
        fflush(stdout);
    }
    return 0;
}
