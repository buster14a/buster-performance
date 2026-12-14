#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef unsigned __int128 U;
typedef __int128 S;
struct __attribute__((packed)) Cell {unsigned char tag; U value;};
unsigned un(U,U),si(S,S),mixed(U,long),extended(long,S),constants(U),truth(U),packed(const struct Cell*,const struct Cell*),global_pair(const U*,unsigned,unsigned),side(U*,U*,unsigned*);
static unsigned cmp64(uint64_t ah,uint64_t al,uint64_t bh,uint64_t bl,int sg)
{
    if (sg) {ah^=UINT64_C(1)<<63;bh^=UINT64_C(1)<<63;}
    int eq=ah==bh&&al==bl,less=ah<bh||(ah==bh&&al<bl);
    return (unsigned)eq | (unsigned)(!eq)*2 | (unsigned)less*4 | (unsigned)(less||eq)*8 |
           (unsigned)(!less&&!eq)*16 | (unsigned)(!less)*32;
}
static uint64_t errs[9], checked;
static void one(uint64_t ah,uint64_t al,uint64_t bh,uint64_t bl)
{
    U a=((U)ah<<64)|al,b=((U)bh<<64)|bl;
    U vals[2]={a,b}; struct Cell cells[2]={{0,a},{0,b}};
    unsigned c=cmp64(ah,al,bh,bl,0);
    unsigned observed=0;
    errs[0]+=un(a,b)!=c;
    errs[1]+=si((S)a,(S)b)!=cmp64(ah,al,bh,bl,1);
    errs[2]+=mixed(a,(long)bl)!=cmp64(ah,al,(bl>>63)?UINT64_MAX:0,bl,0);
    errs[3]+=extended((long)al,(S)b)!=cmp64((al>>63)?UINT64_MAX:0,al,bh,bl,1);
    errs[4]+=constants(a)!=(cmp64(ah,al,0,0,0)|(cmp64(ah,al,1,0,0)<<6)|((unsigned)(ah!=(UINT64_C(1)<<63)||al!=0)<<12));
    unsigned nz=(unsigned)((ah|al)!=0);
    errs[5]+=truth(a)!=((!nz)|(nz<<1)|((nz?13u:6u)<<2)|(nz<<6)|(nz<<7));
    errs[6]+=packed(cells,cells+1)!=c;
    errs[7]+=global_pair(vals,0,1)!=c;
    errs[8]+=side(vals,vals+1,&observed)!=((c>>2)&1u)||observed!=1u;
    checked+=9;
}
int main(void)
{
    const uint64_t anchors[]={0,1,2,0x7fffffff,0x80000000,0xffffffff,UINT64_C(1)<<32,(UINT64_C(1)<<63)-1,UINT64_C(1)<<63,UINT64_MAX-1,UINT64_MAX};
    for (unsigned a=0;a<11;a++) for (unsigned b=0;b<11;b++)
        for (unsigned c=0;c<11;c++) for (unsigned d=0;d<11;d++) one(anchors[a],anchors[b],anchors[c],anchors[d]);
    uint64_t state=UINT64_C(0xa9275bc3ee165827);
    for (unsigned i=0;i<65536;i++) {
        uint64_t v[4];
        for (unsigned j=0;j<4;j++) {state^=state<<13;state^=state>>7;state^=state<<17;v[j]=state;}
        one(v[0],v[1],v[2],v[3]); one(v[0],v[1],v[0],v[3]); one(v[0],v[1],v[2],v[1]);
    }
    printf("%llu checked calls",(unsigned long long)checked);
    unsigned long long errors=0;
    for (unsigned i=0;i<9;i++) {errors+=errs[i];printf(" %llu",(unsigned long long)errs[i]);}
    printf("\n");
    return errors!=0;
}
