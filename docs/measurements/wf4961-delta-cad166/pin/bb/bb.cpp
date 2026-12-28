#include "pin.H"
#include <cstdio>
#include <cstdint>
static KNOB<std::string> dst(KNOB_MODE_WRITEONCE, "pintool", "o", "bb.out", "blocks");
struct Rec {
    uint64_t ip, end;
    uint32_t n, loads, stores, conditional, jumps;
    uint64_t ran, taken;
};
static Rec recs[1000000];
static uint32_t count;
static VOID PIN_FAST_ANALYSIS_CALL hit(Rec *r) { r->ran++; }
static VOID PIN_FAST_ANALYSIS_CALL bran(Rec *r, ADDRINT taken) { r->ran++; r->taken += taken != 0; }
static VOID PIN_FAST_ANALYSIS_CALL rep(Rec *r, ADDRINT first) { r->ran+= first != 0; }
static VOID trace(TRACE tr, VOID *) {
    for(BBL b=TRACE_BblHead(tr); BBL_Valid(b); b=BBL_Next(b)) {
        if(count == 1000000){ PIN_ExitProcess(111); }
        Rec *r=&recs[count++];
        r->ip=BBL_Address(b);
        r->n=BBL_NumIns(b);
        for(INS i=BBL_InsHead(b);INS_Valid(i);i=INS_Next(i)){
            r->end=INS_Address(i);
            r->loads+=INS_IsMemoryRead(i) + INS_HasMemoryRead2(i);
            r->stores+=INS_IsMemoryWrite(i);
            r->jumps+=INS_IsControlFlow(i);
        }
        INS t=BBL_InsTail(b);
        if(INS_HasRealRep(t) && r->n==1){
            INS_InsertCall(t,IPOINT_BEFORE,AFUNPTR(rep),IARG_FAST_ANALYSIS_CALL,IARG_PTR,r,IARG_FIRST_REP_ITERATION,IARG_END);
        }else if(INS_IsBranch(t) && INS_HasFallThrough(t)){
            r->conditional=1;
            INS_InsertCall(t,IPOINT_BEFORE,AFUNPTR(bran),IARG_FAST_ANALYSIS_CALL,IARG_PTR,r,IARG_BRANCH_TAKEN,IARG_END);
        }else{
            BBL_InsertCall(b,IPOINT_BEFORE,AFUNPTR(hit),IARG_FAST_ANALYSIS_CALL,IARG_PTR,r,IARG_END);
        }
    }
}
static VOID finish(INT32, VOID *) {
    FILE *f=fopen(dst.Value().c_str(),"wb");
    fwrite(recs,sizeof(*recs),count,f);
    fclose(f);
}
int main(int argc,char **argv){
    if(PIN_Init(argc,argv))return 1;
    TRACE_AddInstrumentFunction(trace,nullptr);
    PIN_AddFiniFunction(finish,nullptr);
    PIN_StartProgram();
    return 0;
}
