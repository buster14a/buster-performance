#include "pin.H"
#include <cstdio>
#include <map>
#include <string>
static KNOB<std::string> ko(KNOB_MODE_WRITEONCE, "pintool", "o", "ins.tsv", "output");
static KNOB<std::string> kf(KNOB_MODE_WRITEONCE, "pintool", "f", "", "function");
static std::map<ADDRINT, UINT64*> m;
static VOID PIN_FAST_ANALYSIS_CALL add(UINT64* c) { *c += 1; }
static VOID rtn(RTN r, VOID*) { if (RTN_Name(r) != kf.Value()) return; RTN_Open(r); for (INS i = RTN_InsHead(r); INS_Valid(i); i = INS_Next(i)) { UINT64* c = new UINT64(0); m[INS_Address(i)] = c; INS_InsertCall(i, IPOINT_BEFORE, (AFUNPTR)add, IARG_FAST_ANALYSIS_CALL, IARG_PTR, c, IARG_END); } RTN_Close(r); }
static VOID fini(INT32, VOID*) { FILE* f = fopen(ko.Value().c_str(), "w"); for (auto& p : m) fprintf(f, "%lx\t%lu\n", (unsigned long)p.first, (unsigned long)*p.second); fclose(f); }
int main(int c, char** v) { PIN_InitSymbols(); if (PIN_Init(c, v)) return 1; RTN_AddInstrumentFunction(rtn, 0); PIN_AddFiniFunction(fini, 0); PIN_StartProgram(); return 0; }
