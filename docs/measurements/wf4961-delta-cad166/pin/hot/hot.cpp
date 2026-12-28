#include "pin.H"
#include <cstdio>
#include <cstdint>
static KNOB<std::string> dst(KNOB_MODE_WRITEONCE, "pintool", "o", "hot.out", "expressions");
#include "record.h"
static Rec recs[300000], *cur;
static uint32_t count, depth, ids[1024];
static VOID PIN_FAST_ANALYSIS_CALL hit(UINT32 n, UINT32 meta)
{
    if(cur)
    {
        if(meta&1u)cur->direct+=n;
        else cur->external+=n;
        cur->calls+=(meta>>1)&1u;
        cur->branches+=(meta>>2)&1u;
        cur->loads+=(meta>>8)&255u;
        cur->stores+=meta>>16;
    }
}
static VOID enter(ADDRINT p, ADDRINT d, ADDRINT stk)
{
    if(depth==1024||count==300000) PIN_ExitProcess(111);
    if(cur)++cur->child;
    ids[depth]=count++;
    cur=&recs[ids[depth]];
    cur->depth=depth++;
    cur->p=(uint32_t)p;
    cur->d=(uint32_t)d;
    PIN_SafeCopy(&cur->caller,(void*)stk,8);
    ADDRINT k=0;
    PIN_SafeCopy(&k,(void*)0xc11af8,8);
    if(PIN_SafeCopy(cur->kinds,(void*)(k+cur->p),64)!=64)PIN_ExitProcess(112);
}
static VOID leave(ADDRINT v, ADDRINT d)
{
    if(!cur) PIN_ExitProcess(113);
    cur->v=v;
    cur->next=(uint32_t)d;
    cur->cc=(uint32_t)(d>>32);
    --depth;
    cur=depth?&recs[ids[depth-1u]]:nullptr;
}
static VOID trace(TRACE tr, VOID *)
{
    for(BBL b=TRACE_BblHead(tr); BBL_Valid(b); b=BBL_Next(b))
    {
        ADDRINT ip=BBL_Address(b);
        INS h=BBL_InsHead(b);
        if(ip==0x50cac0)
            INS_InsertCall(h,IPOINT_BEFORE,AFUNPTR(enter),IARG_CALL_ORDER,CALL_ORDER_FIRST,IARG_REG_VALUE,REG_GDI,IARG_REG_VALUE,REG_GSI,IARG_REG_VALUE,REG_STACK_PTR,IARG_END);
        INS t=BBL_InsTail(b);
        unsigned info=(unsigned)(ip>=0x50cac0&&ip<0x50daa4)|((unsigned)INS_IsCall(t)<<1)|((unsigned)(INS_IsBranch(t)&&INS_HasFallThrough(t))<<2);
        for(INS i=h;INS_Valid(i);i=INS_Next(i))
        {
            info+=(unsigned)(INS_IsMemoryRead(i)+INS_HasMemoryRead2(i))<<8;
            info+=(unsigned)INS_IsMemoryWrite(i)<<16;
        }
        INS_InsertCall(h,IPOINT_BEFORE,AFUNPTR(hit),IARG_FAST_ANALYSIS_CALL,IARG_UINT32,BBL_NumIns(b),IARG_UINT32,info,IARG_END);
        if(INS_Address(t)==0x50d66e)
            INS_InsertCall(t,IPOINT_BEFORE,AFUNPTR(leave),IARG_CALL_ORDER,CALL_ORDER_LAST,IARG_REG_VALUE,REG_GAX,IARG_REG_VALUE,REG_GDX,IARG_END);
    }
}
static VOID finish(INT32, VOID *)
{
    FILE *f=fopen(dst.Value().c_str(),"wb");
    fwrite(recs,sizeof(*recs),count,f);
    fclose(f);
    if(depth)fprintf(stderr,"unclosed %u\n",depth);
}
int main(int argc,char **argv)
{
    if(PIN_Init(argc,argv))return 1;
    TRACE_AddInstrumentFunction(trace,nullptr);
    PIN_AddFiniFunction(finish,nullptr);
    PIN_StartProgram();
    return 0;
}
