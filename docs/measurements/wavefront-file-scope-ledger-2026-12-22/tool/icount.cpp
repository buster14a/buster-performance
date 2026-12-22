// Exact retired instructions by (function, engine stage). Stage marks: wf_perf_switch_cold's first argument register.
#include "pin.H"
#include <cstdio>
#include <vector>
#include <string>
#define NS 16u
static KNOB<std::string> ko(KNOB_MODE_WRITEONCE, "pintool", "o", "icount.tsv", "output");
static std::vector<std::string> names;
static UINT64* cnt; static UINT64 calls[65536]; static UINT64 stage = 15; static UINT64 marks;
static const UINT32 MAXR = 65536;
static VOID PIN_FAST_ANALYSIS_CALL add(UINT64* base, UINT32 n) { base[stage] += n; }
static VOID PIN_FAST_ANALYSIS_CALL call1(UINT64* c) { *c += 1; }
static VOID mark(ADDRINT a) { UINT32 s = (UINT32)a; marks += 1; if (s < NS) stage = s; }
static UINT32 id_of(RTN r) {
  if (!RTN_Valid(r)) return 0;
  const std::string& n = RTN_Name(r);
  for (UINT32 i = names.size(); i-- > 1;) if (names[i] == n) return i;
  names.push_back(n); if (names.size() >= MAXR) PIN_ExitProcess(9);
  return (UINT32)names.size() - 1;
}
static VOID rtn(RTN r, VOID*) {
  UINT32 id = id_of(r); RTN_Open(r);
  RTN_InsertCall(r, IPOINT_BEFORE, (AFUNPTR)call1, IARG_FAST_ANALYSIS_CALL, IARG_PTR, &calls[id], IARG_END);
  if (RTN_Name(r).rfind("wf_perf_switch_cold", 0) == 0) RTN_InsertCall(r, IPOINT_BEFORE, (AFUNPTR)mark, IARG_REG_VALUE, REG_RDI, IARG_END);
  RTN_Close(r);
}
static VOID trace(TRACE t, VOID*) {
  UINT32 id = id_of(TRACE_Rtn(t));
  for (BBL b = TRACE_BblHead(t); BBL_Valid(b); b = BBL_Next(b))
    BBL_InsertCall(b, IPOINT_ANYWHERE, (AFUNPTR)add, IARG_FAST_ANALYSIS_CALL, IARG_PTR, cnt + (UINT64)id * NS, IARG_UINT32, BBL_NumIns(b), IARG_END);
}
static VOID fini(INT32, VOID*) {
  FILE* f = fopen(ko.Value().c_str(), "w");
  fprintf(f, "marks\t%lu\n", (unsigned long)marks);
  for (UINT32 i = 0; i < names.size(); i++) { UINT64 s = 0; for (UINT32 k = 0; k < NS; k++) s += cnt[(UINT64)i*NS+k]; if (!s) continue;
    fprintf(f, "%s\t%lu\t%lu", names[i].c_str(), (unsigned long)calls[i], (unsigned long)s); for (UINT32 k = 0; k < NS; k++) fprintf(f, "\t%lu", (unsigned long)cnt[(UINT64)i*NS+k]); fprintf(f, "\n"); }
  fclose(f);
}
int main(int c, char** v) { PIN_InitSymbols(); if (PIN_Init(c, v)) return 1; cnt = (UINT64*)calloc((size_t)MAXR*NS, 8); names.push_back("?");
  RTN_AddInstrumentFunction(rtn, 0); TRACE_AddInstrumentFunction(trace, 0); PIN_AddFiniFunction(fini, 0); PIN_StartProgram(); return 0; }
