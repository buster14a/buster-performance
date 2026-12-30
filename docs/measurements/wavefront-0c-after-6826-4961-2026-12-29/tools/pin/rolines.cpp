// The 64-byte lines of the image outside its code that a process reads or writes.
#include "pin.H"
#include <cstdio>
#include <set>
#include <string>
KNOB<std::string> KnobOut(KNOB_MODE_WRITEONCE, "pintool", "o", "rolines.out", "output");
static std::set<ADDRINT> R; static ADDRINT hi;
static VOID T(ADDRINT a, UINT32 n) { if (a < hi) for (ADDRINT l = a >> 6; l <= (a + n - 1) >> 6; l++) R.insert(l); }
static VOID Trace(TRACE tr, VOID*) { for (BBL q = TRACE_BblHead(tr); BBL_Valid(q); q = BBL_Next(q)) for (INS i = BBL_InsHead(q); INS_Valid(i); i = INS_Next(i)) if (INS_IsStandardMemop(i)) for (UINT32 m = 0; m < INS_MemoryOperandCount(i); m++) INS_InsertPredicatedCall(i, IPOINT_BEFORE, (AFUNPTR)T, IARG_MEMORYOP_EA, m, IARG_UINT32, (UINT32)INS_MemoryOperandSize(i, m), IARG_END); }
static VOID Img(IMG img, VOID*) { if (IMG_IsMainExecutable(img)) hi = 0x6a8000; }
static VOID Fini(INT32, VOID*) { FILE* f = fopen(KnobOut.Value().c_str(), "w"); for (std::set<ADDRINT>::iterator i = R.begin(); i != R.end(); ++i) fprintf(f, "%lx\n", (unsigned long)*i << 6); fclose(f); }
int main(int c, char** v) { if (PIN_Init(c, v)) return 1; IMG_AddInstrumentFunction(Img, 0); TRACE_AddInstrumentFunction(Trace, 0); PIN_AddFiniFunction(Fini, 0); PIN_StartProgram(); return 0; }
