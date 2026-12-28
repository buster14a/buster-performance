#include <stdint.h>
#include <stdio.h>
#include <immintrin.h>
#include <buster/compiler/engine.h>
#include "lut.inc"
#include "order.inc"
int main(void)
{
    static const uint8_t reps[9]={WF_TOK_ASSIGN,WF_TOK_BITOR,WF_TOK_BITXOR,WF_TOK_AMP,WF_TOK_EQ,WF_TOK_LT,WF_TOK_SHL,WF_TOK_PLUS,WF_TOK_STAR};
    uint32_t cases=0;
    for(uint32_t n=0u,num=1u;n<=7u;n++,num*=9u)
    {
        for(uint32_t i=0u;i<num;i++)
        {
            uint8_t op[16]={0};
            uint32_t stack[8],top=0,x=i;
            uint64_t expected=0u;
            uint32_t ord[8],step=0u;
            for(uint32_t j=0u;j<=n;j++)
            {
                if(j<n){op[j]=reps[x%9u];x/=9u;}
                const uint32_t code=wf_op_lut32[op[j]], cut=code&0xffff8000u;
                while(top&&stack[top-1]>cut){--top;expected|=(uint64_t)((j<<3)|ord[top])<<(8*step++);}
                ord[top]=j;
                if(j<n)stack[top++]=code&~0x8000u;
            }
            const uint64_t got=wf_expr_columns(_mm_loadu_si128((const __m128i*)op),n);
            if(expected!=got){fprintf(stderr,"n%u i%u got %016lx expected %016lx\n",n,i,got,expected);return 1;}
            ++cases;
        }
    }
    printf("%u precedence sequences verified\n",cases);
    return 0;
}
