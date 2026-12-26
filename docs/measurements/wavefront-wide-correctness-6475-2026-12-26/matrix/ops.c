#include "types.h"
#define F(OP,A,B,T) int FN(OP,A,B,T)(A a, B b, T *out) { return __builtin_##OP##_overflow(a,b,out); }
#define DEF(A,B,T) F(add,A,B,T) F(sub,A,B,T) F(mul,A,B,T)
PAIRS(DEF)
