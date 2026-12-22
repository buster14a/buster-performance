// One element at a time: -O2 without vectorizing or unrolling. The serial loop a fallback would run, and every check's reference.
#include "s0.h"
#define FN(name) S0_CAT(serial, name)
#include "loops.inc"
