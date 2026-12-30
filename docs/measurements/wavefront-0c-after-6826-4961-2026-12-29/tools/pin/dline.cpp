// Which cache lines a process asks L2 for that it hasn't: L1D 48 KiB 12-way, L1I 32 KiB 8-way, L2 1 MiB 16-way, all empty at the start.
// A line for each instruction and 4 KiB page: ip, page, loads and stores of lines never touched before, loads and stores of lines that L2 lost; code as page of the ip with kind c.
#include "pin.H"
#include <cstdio>
#include <map>
#include <string>
#include <unordered_set>
KNOB<std::string> KnobOut(KNOB_MODE_WRITEONCE, "pintool", "o", "dline.out", "output");
struct C { ADDRINT* t; UINT32 sets, ways; bool hit(ADDRINT l) { ADDRINT* s = t + (l & (sets - 1)) * ways; UINT32 j = 0; while (j < ways && s[j] != l) j++; bool h = j < ways; if (!h) j = ways - 1; for (; j > 0; j--) s[j] = s[j - 1]; s[0] = l; return h; } };
static ADDRINT a1[64 * 12], a2[64 * 8], a3[1024 * 16]; static C D = { a1, 64, 12 }, I = { a2, 64, 8 }, L = { a3, 1024, 16 };
static std::unordered_set<ADDRINT> seen; static std::map<std::pair<ADDRINT, ADDRINT>, UINT32[4]> M; static UINT64 loads, stores, dm, im, ic, il;
static VOID A(ADDRINT ip, ADDRINT a, UINT32 n, UINT32 w) { if (w) stores++; else loads++; for (ADDRINT l = a >> 6; l <= (a + n - 1) >> 6; l++) if (!D.hit(l)) { dm++; if (!L.hit(l)) { bool cold = seen.insert(l).second; M[std::make_pair(ip, l >> 6)][(cold ? 0 : 2) + w]++; } } }
static VOID X(ADDRINT a, UINT32 n) { for (ADDRINT l = a >> 6; l <= (a + n - 1) >> 6; l++) if (!I.hit(l)) { im++; if (!L.hit(l)) { if (seen.insert(l).second) ic++; else il++; } } }
static VOID Trace(TRACE tr, VOID*) { for (BBL q = TRACE_BblHead(tr); BBL_Valid(q); q = BBL_Next(q)) { BBL_InsertCall(q, IPOINT_BEFORE, (AFUNPTR)X, IARG_ADDRINT, BBL_Address(q), IARG_UINT32, (UINT32)BBL_Size(q), IARG_END);
    for (INS i = BBL_InsHead(q); INS_Valid(i); i = INS_Next(i)) if (INS_IsStandardMemop(i)) for (UINT32 m = 0; m < INS_MemoryOperandCount(i); m++) INS_InsertPredicatedCall(i, IPOINT_BEFORE, (AFUNPTR)A, IARG_INST_PTR, IARG_MEMORYOP_EA, m, IARG_UINT32, (UINT32)INS_MemoryOperandSize(i, m), IARG_UINT32, INS_MemoryOperandIsWritten(i, m) ? 1 : 0, IARG_END); } }
static VOID Fini(INT32, VOID*) { FILE* f = fopen(KnobOut.Value().c_str(), "w"); fprintf(f, "# loads %lu stores %lu L1D misses %lu; L1I misses %lu, of them new to L2 %lu, lost by L2 %lu\n", (unsigned long)loads, (unsigned long)stores, (unsigned long)dm, (unsigned long)im, (unsigned long)ic, (unsigned long)il); for (std::map<std::pair<ADDRINT, ADDRINT>, UINT32[4]>::iterator i = M.begin(); i != M.end(); ++i) fprintf(f, "%lx %lx %u %u %u %u\n", (unsigned long)i->first.first, (unsigned long)i->first.second << 12, i->second[0], i->second[1], i->second[2], i->second[3]); fclose(f); }
int main(int c, char** v) { if (PIN_Init(c, v)) return 1; TRACE_AddInstrumentFunction(Trace, 0); PIN_AddFiniFunction(Fini, 0); PIN_StartProgram(); return 0; }
