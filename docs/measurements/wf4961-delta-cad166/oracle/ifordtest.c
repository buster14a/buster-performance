#include <stdint.h>
#include <stdio.h>
#include <immintrin.h>
#include <buster/compiler/engine.h>
#include "ifprec.inc"
#include "iford.inc"
static unsigned seed=0x4961ae27u;
static unsigned r(void)
{
    seed^=seed<<13u;
    seed^=seed>>17u;
    seed^=seed<<5u;
    return seed;
}
static uint8_t reps[10]={WF_TOK_LOR,WF_TOK_LAND,WF_TOK_BITOR,WF_TOK_BITXOR,WF_TOK_AMP,WF_TOK_EQ,WF_TOK_LT,WF_TOK_SHL,WF_TOK_PLUS,WF_TOK_STAR};
static bool check(uint32_t n,uint32_t pattern,bool nested)
{
    uint8_t tokens[64]={0};
    uint64_t ops=0,opens=0,closes=0;
    uint32_t i=0u;
    uint32_t stack[32],st=0;
    uint32_t keys[8];
    uint64_t order=0u,operators=0u;
    uint32_t step=0;
    uint32_t level=0u;
    bool valid=true;
    for(uint32_t j=0u;j<=n;++j)
    {
        const uint32_t op=(j==n)?0u:reps[pattern%10u];
        pattern/=10u;
        uint32_t lp=nested?r()%4u:j==0;
        if(j==0){++lp;if(nested && (r()&15u)==0u)lp+=12u;}
        while(lp!=0u && i+2u*(n-j)+level+4u<64u)
        {
            stack[st++]=0xffu;
            opens|=UINT64_C(1)<<i++;
            level++;
            lp--;
        }
        ++i;
        uint32_t rp=j==n?level:nested?r()%(level+1u):0u;
        while(rp)
        {
            while(st && stack[st-1]!=0xffu)order|=(uint64_t)(j*8u+stack[--st])<<(8u*step++);
            if(!st) __builtin_trap();
            st--;
            closes|=UINT64_C(1)<<i++;
            level--;
            rp--;
        }
        if(j==n)break;
        valid=valid && level>0 && level<16;
        keys[j]=wf_pp_prec[op];
        while(st>0 && stack[st-1]!=0xffu && keys[stack[st-1]]>=keys[j])order|=(uint64_t)(j*8u+stack[--st])<<(8u*step++);
        stack[st++]=j;
        tokens[i]=op;
        ops|=UINT64_C(1)<<i++;
        operators|=(uint64_t)op<<(8u*j);
    }
    while(st){if(stack[st-1]==0xffu)__builtin_trap(); order|=(uint64_t)(n*8u+stack[--st])<<(8u*step++);}
    if(step!=n||i>=64)__builtin_trap();
    uint64_t a=0,b=0;
    const bool ok=wf_ifx_order(_mm512_loadu_si512(tokens),opens,closes,ops,n,&a,&b);
    if(ok!=valid || (ok&&(a!=order||b!=operators)))
    { fprintf(stderr,"n=%u seed=%u expected=%u/%lx/%lx got=%u/%lx/%lx\n",n,seed,valid,order,operators,ok,a,b);return false;}
    return true;
}
int main(void)
{
    uint32_t cases=0;
    for(uint32_t n=0,nn=1;n<8;n++,nn*=10u)
    {
        for(uint32_t j=0;j<nn;j++)
        {
            if(!check(n,j,false))return 1;
            ++cases;
        }
    }
    printf("%u precedence sequences verified\n",cases);
    for(uint32_t i=0;i<2000000u;i++)
    {
        unsigned n=r()%8u;
        if(!check(n,r(),true))return 1;
    }
    puts("2000000 parenthesized sequences verified");
    return 0;
}
